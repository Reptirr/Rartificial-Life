#pragma once

#include <QChartView>
#include <QChart>
#include <QXYSeries>
#include <QValueAxis>
#include <QTimer>
#include <QLabel>
#include <QCursor>
#include <QHash>
#include <QList>
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <limits>

// ---- Чистая математика диапазонов (без Qt) ----
namespace chartmath {

// Максимальное приближение относительно полного вида.
constexpr double kMaxZoom = 200.0;

struct Range {
    double xLo = 0, xHi = 10;
    double yLo = 0, yHi = 1;
};

inline bool isValid(const Range &r) {
    return std::isfinite(r.xLo) && std::isfinite(r.xHi) &&
           std::isfinite(r.yLo) && std::isfinite(r.yHi) &&
           r.xHi > r.xLo && r.yHi > r.yLo;
}

// «Красивый» шаг делений: число делений на диапазоне всегда <= target.
inline double niceStep(double range, int target) {
    double raw = range / target;
    if (!(raw > 0) || !std::isfinite(raw)) return 1;
    double mag = std::pow(10.0, std::floor(std::log10(raw)));
    double n = raw / mag;
    double s = n <= 1 ? 1 : n <= 2 ? 2 : n <= 5 ? 5 : 10;
    return s * mag;
}

// Сдвигает/сжимает [lo, hi], чтобы он не выходил за [limLo, limHi]
// и не был уже, чем (limHi - limLo) / kMaxZoom.
inline void clampRange(double &lo, double &hi, double limLo, double limHi) {
    const double limSpan = limHi - limLo;
    if (!(limSpan > 0)) return;
    const double minSpan = limSpan / kMaxZoom;
    double span = hi - lo;
    if (span < minSpan) {
        const double c = (lo + hi) / 2;
        lo = c - minSpan / 2;
        hi = c + minSpan / 2;
        span = minSpan;
    }
    if (span >= limSpan) { lo = limLo; hi = limHi; return; }
    if (lo < limLo) { hi += limLo - lo; lo = limLo; }
    if (hi > limHi) { lo -= hi - limHi; hi = limHi; }
}

// Полный вид: все данные + отступы. Всегда валиден.
inline Range fullRange(double maxX, double minY, double maxY) {
    Range r;
    r.xLo = 0;
    r.xHi = maxX > 0 ? maxX * 1.1 : 10;

    if (!std::isfinite(minY) || !std::isfinite(maxY) || maxY < minY) {
        r.yLo = 0; r.yHi = 1;
        return r;
    }
    const double span = maxY - minY;
    double pad;
    if (span > 0) pad = span * 0.15;
    else pad = std::abs(maxY) > 0 ? std::abs(maxY) * 0.1 : 1.0;

    r.yLo = minY - pad;
    r.yHi = maxY + pad;

    // Защита от вырожденного диапазона (шаг делений меньше ulp -> бесконечный
    // цикл генерации делений внутри QValueAxis).
    const double minSpan = std::max(1e-12, 1e-9 * std::max(std::abs(r.yLo), std::abs(r.yHi)));
    if (r.yHi - r.yLo < minSpan) {
        const double c = (r.yLo + r.yHi) / 2;
        r.yLo = c - minSpan / 2;
        r.yHi = c + minSpan / 2;
    }
    return r;
}

inline double approach(double cur, double tgt, double k) { return cur + (tgt - cur) * k; }

// Автомасштаб: расширение мгновенное (данные никогда не выходят из кадра),
// сужение плавное.
inline Range stepAuto(const Range &c, const Range &t, double k) {
    Range r;
    r.xLo = t.xLo < c.xLo ? t.xLo : approach(c.xLo, t.xLo, k);
    r.xHi = t.xHi > c.xHi ? t.xHi : approach(c.xHi, t.xHi, k);
    r.yLo = t.yLo < c.yLo ? t.yLo : approach(c.yLo, t.yLo, k);
    r.yHi = t.yHi > c.yHi ? t.yHi : approach(c.yHi, t.yHi, k);
    return r;
}

// Ручной зум: всё плавно.
inline Range stepManual(const Range &c, const Range &t, double k) {
    return {approach(c.xLo, t.xLo, k), approach(c.xHi, t.xHi, k),
            approach(c.yLo, t.yLo, k), approach(c.yHi, t.yHi, k)};
}

inline bool converged(const Range &c, const Range &t) {
    const double sx = t.xHi - t.xLo, sy = t.yHi - t.yLo;
    return std::abs(c.xLo - t.xLo) <= 1e-3 * sx && std::abs(c.xHi - t.xHi) <= 1e-3 * sx &&
           std::abs(c.yLo - t.yLo) <= 1e-3 * sy && std::abs(c.yHi - t.yHi) <= 1e-3 * sy;
}

} // namespace chartmath


// View для любого QChart с QValueAxis по X и Y и QXYSeries (линии, точки).
// Сам ничего не знает про данные: границы берёт из серий, которые сейчас
// лежат в чарте, поэтому смена серии / добавление точек подхватываются сами.
//
//   - автомасштаб по данным (расширение мгновенное, сужение плавное)
//   - колесо: зум по X, Ctrl+колесо: зум по Y (вокруг курсора)
//   - левая кнопка: перетаскивание
//   - двойной клик: вернуться к автомасштабу
//   - подсказка с ближайшей точкой под курсором
//
// Требование: точки в сериях отсортированы по X (для поиска ближайшей).
class StatChartView : public QChartView {
    using Range = chartmath::Range;

    static constexpr int kFrameMs = 16;       // период кадра
    static constexpr double kSmooth = 0.35;   // доля пути к цели за кадр
    static constexpr double kTipRadius = 10;  // px: насколько близко нужен курсор к точке

    QTimer *frame_{};
    QLabel *tip_{};

    Range target_;                  // куда плавно едем
    bool auto_range_ = true;
    bool dragging_ = false;
    QPoint last_pos_;

    // границы данных; считаются инкрементально, см. refreshBounds()
    QHash<const QXYSeries *, qsizetype> seen_;
    double max_x_ = 0;
    double min_y_ = std::numeric_limits<double>::infinity();
    double max_y_ = -std::numeric_limits<double>::infinity();

    // ---------- оси ----------

    QValueAxis *axis(Qt::Orientation o) const {
        if (!chart()) return nullptr;
        for (auto *a: chart()->axes(o)) {
            if (auto *v = qobject_cast<QValueAxis *>(a)) {
                // динамические деления: шаг задаём сами в applyRange
                if (v->tickType() != QValueAxis::TicksDynamic) {
                    v->setTickType(QValueAxis::TicksDynamic);
                    v->setTickAnchor(0);
                    v->setMinorTickCount(1);
                    v->setMinorGridLineVisible(true);
                }
                return v;
            }
        }
        return nullptr;
    }

    Range currentRange() const {
        auto *ax = axis(Qt::Horizontal);
        auto *ay = axis(Qt::Vertical);
        if (!ax || !ay) return {};
        return {ax->min(), ax->max(), ay->min(), ay->max()};
    }

    Range fullRange() const {
        return chartmath::fullRange(max_x_, min_y_, max_y_);
    }

    Range clamped(Range r) const {
        const Range full = fullRange();
        chartmath::clampRange(r.xLo, r.xHi, full.xLo, full.xHi);
        chartmath::clampRange(r.yLo, r.yHi, full.yLo, full.yHi);
        return r;
    }

    // Порядок важен: QValueAxis с TicksDynamic строит деления сразу при setRange
    // по текущему tickInterval. Если диапазон резко вырос, а шаг остался старым,
    // получаются миллионы делений и GUI замирает. Поэтому при росте диапазона
    // сначала меняем шаг, при сжатии сначала диапазон.
    void applyRange(const Range &r) {
        if (!chartmath::isValid(r)) return;
        auto *ax = axis(Qt::Horizontal);
        auto *ay = axis(Qt::Vertical);
        if (!ax || !ay) return;

        auto apply = [](QValueAxis *axis, double lo, double hi, double interval) {
            if (hi - lo >= axis->max() - axis->min()) {
                axis->setTickInterval(interval);
                axis->setRange(lo, hi);
            } else {
                axis->setRange(lo, hi);
                axis->setTickInterval(interval);
            }
        };
        // по X примерно одно деление на 55 px (от 10 до 40)
        const double pw = chart()->plotArea().width();
        const int xTicks = pw > 0 ? std::clamp(static_cast<int>(pw / 55.0), 10, 40) : 16;
        apply(ax, r.xLo, r.xHi, chartmath::niceStep(r.xHi - r.xLo, xTicks));
        apply(ay, r.yLo, r.yHi, chartmath::niceStep(r.yHi - r.yLo, 6));
    }

    // ---------- данные ----------

    // Обновляет границы данных по сериям чарта. Новые точки досчитываются с
    // последней просмотренной, полный пересчёт только когда набор серий изменился
    // или серия стала короче. Возвращает true, если границы могли измениться.
    bool refreshBounds() {
        if (!chart()) return false;

        QList<const QXYSeries *> cur;
        for (auto *s: chart()->series()) {
            if (auto *xy = qobject_cast<QXYSeries *>(s)) cur.append(xy);
        }

        bool reset = cur.size() != seen_.size();
        for (auto *s: cur) {
            auto it = seen_.constFind(s);
            if (it == seen_.constEnd() || *it > s->count()) reset = true;
        }
        if (reset) {
            seen_.clear();
            max_x_ = 0;
            min_y_ = std::numeric_limits<double>::infinity();
            max_y_ = -std::numeric_limits<double>::infinity();
        }

        bool changed = reset;
        for (auto *s: cur) {
            qsizetype &from = seen_[s];
            const qsizetype n = s->count();
            for (qsizetype i = from; i < n; ++i) {
                const QPointF p = s->at(i);
                if (!std::isfinite(p.x()) || !std::isfinite(p.y())) continue;
                max_x_ = std::max(max_x_, p.x());
                min_y_ = std::min(min_y_, p.y());
                max_y_ = std::max(max_y_, p.y());
            }
            if (n != from) changed = true;
            from = n;
        }
        return changed;
    }

    void onFrame() {
        if (!axis(Qt::Horizontal) || !axis(Qt::Vertical)) return;

        refreshBounds();
        if (auto_range_) target_ = fullRange();

        const Range cur = currentRange();
        Range next;
        if (chartmath::converged(cur, target_)) next = target_;
        else if (auto_range_) next = chartmath::stepAuto(cur, target_, kSmooth);
        else next = chartmath::stepManual(cur, target_, kSmooth);
        applyRange(next);
    }

    // ---------- подсказка ----------

    void hideTip() { tip_->hide(); }

    // Ближайшая к курсору точка среди всех серий (бинарный поиск по X).
    void updateTip(const QPoint &pos) {
        if (!chart()) { hideTip(); return; }

        const QPointF cp = chart()->mapFromScene(mapToScene(pos));
        if (!chart()->plotArea().contains(cp)) { hideTip(); return; }

        const QXYSeries *best = nullptr;
        QPointF best_pt;
        double best_d = kTipRadius;

        for (auto *s: chart()->series()) {
            auto *xy = qobject_cast<QXYSeries *>(s);
            if (!xy || !xy->isVisible() || xy->count() == 0) continue;

            const double vx = chart()->mapToValue(cp, xy).x();
            qsizetype lo = 0, hi = xy->count();
            while (lo < hi) {
                const qsizetype mid = (lo + hi) / 2;
                if (xy->at(mid).x() < vx) lo = mid + 1;
                else hi = mid;
            }
            for (qsizetype i = lo - 1; i <= lo; ++i) {
                if (i < 0 || i >= xy->count()) continue;
                const QPointF p = xy->at(i);
                const QPointF pp = chart()->mapToPosition(p, xy);
                const double d = std::hypot(pp.x() - cp.x(), pp.y() - cp.y());
                if (d < best_d) {
                    best_d = d;
                    best = xy;
                    best_pt = p;
                }
            }
        }

        if (!best) { hideTip(); return; }

        auto *ax = axis(Qt::Horizontal);
        auto *ay = axis(Qt::Vertical);
        const QString xn = ax && !ax->titleText().isEmpty() ? ax->titleText() : QStringLiteral("x");
        const QString yn = ay && !ay->titleText().isEmpty() ? ay->titleText() : QStringLiteral("y");
        tip_->setText(QString("%1\n%2: %3\n%4: %5")
                          .arg(best->name())
                          .arg(xn)
                          .arg(QString::number(best_pt.x(), 'g', 6))
                          .arg(yn)
                          .arg(QString::number(best_pt.y(), 'g', 5)));
        tip_->adjustSize();

        QPoint p = pos + QPoint(14, 14);
        p.setX(std::clamp(p.x(), 0, std::max(0, viewport()->width() - tip_->width())));
        p.setY(std::clamp(p.y(), 0, std::max(0, viewport()->height() - tip_->height())));
        tip_->move(p);
        tip_->show();
        tip_->raise();
    }

protected:
    void resizeEvent(QResizeEvent *event) override {
        QChartView::resizeEvent(event);
        if (chart()) applyRange(currentRange());   // пересчитать густоту делений
    }

    void leaveEvent(QEvent *event) override {
        hideTip();
        QChartView::leaveEvent(event);
    }

    void wheelEvent(QWheelEvent *event) override {
        const int dy = event->angleDelta().y();
        if (dy == 0 || !chart()) {
            event->ignore();
            return;
        }
        // один «щелчок» колеса (120) = шаг 0.8; на тачпадах пропорционально меньше
        const double factor = std::pow(0.8, dy / 120.0);

        const QRectF pa = chart()->plotArea();
        if (pa.width() <= 0 || pa.height() <= 0) return;
        const QPointF p = chart()->mapFromScene(mapToScene(event->position().toPoint()));
        // положение курсора внутри области графика (0..1); вне неё берём край
        const double fx = std::clamp((p.x() - pa.left()) / pa.width(), 0.0, 1.0);
        const double fy = std::clamp((pa.bottom() - p.y()) / pa.height(), 0.0, 1.0);

        // в ручном режиме наращиваем зум от цели, а не от промежуточного кадра
        Range r = auto_range_ ? currentRange() : target_;

        if (event->modifiers() & Qt::ControlModifier) {
            const double a = r.yLo + fy * (r.yHi - r.yLo);   // значение под курсором
            r.yLo = a - (a - r.yLo) * factor;
            r.yHi = a + (r.yHi - a) * factor;
        } else {
            const double a = r.xLo + fx * (r.xHi - r.xLo);
            r.xLo = a - (a - r.xLo) * factor;
            r.xHi = a + (r.xHi - a) * factor;
        }

        auto_range_ = false;
        target_ = clamped(r);
        hideTip();
        event->accept();
    }

    void mousePressEvent(QMouseEvent *event) override {
        hideTip();
        if (event->button() == Qt::LeftButton) {
            dragging_ = true;
            last_pos_ = event->pos();
            event->accept();
            return;
        }
        QChartView::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        if (!dragging_) {
            updateTip(event->pos());
            QChartView::mouseMoveEvent(event);
            return;
        }
        const QPoint d = event->pos() - last_pos_;
        last_pos_ = event->pos();
        chart()->scroll(-d.x(), d.y());
        applyRange(clamped(currentRange()));
        auto_range_ = false;
        target_ = currentRange();   // чтобы кадровый таймер не тянул обратно
        event->accept();
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        if (dragging_) {
            dragging_ = false;
            event->accept();
            return;
        }
        QChartView::mouseReleaseEvent(event);
    }

    void mouseDoubleClickEvent(QMouseEvent *event) override {
        auto_range_ = true;
        event->accept();
    }

public:
    /// Используется, когда набор точек серии заменяется целиком, а не дополняется.
    void resetDataBounds() {
        seen_.clear();
        max_x_ = 0;
        min_y_ = std::numeric_limits<double>::infinity();
        max_y_ = -std::numeric_limits<double>::infinity();
    }

    explicit StatChartView(QWidget *parent = nullptr) : QChartView(parent) {
        setMouseTracking(true);
        setRenderHint(QPainter::Antialiasing);
        setFrameShape(QFrame::NoFrame);

        tip_ = new QLabel(viewport());
        tip_->setStyleSheet("QLabel { background:#232323; color:#CCCCCC; border:1px solid #555555;"
                            " border-radius:4px; padding:4px 6px; }");
        tip_->setAttribute(Qt::WA_TransparentForMouseEvents);
        tip_->hide();

        // Покадровое обновление: границы данных + плавный шаг диапазона.
        // Когда ничего не меняется, кадр почти бесплатный.
        frame_ = new QTimer(this);
        frame_->setTimerType(Qt::PreciseTimer);
        frame_->setInterval(kFrameMs);
        connect(frame_, &QTimer::timeout, this, [this] { onFrame(); });
        frame_->start();
    }
};