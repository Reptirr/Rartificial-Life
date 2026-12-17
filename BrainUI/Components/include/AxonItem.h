#pragma once
#include <NeuronItem.h>
#include <SynapsItem.h>
#include <UIComponent.h>
#include <QStyleOption>

inline QPainterPath smoothPath(const QVector<QPointF> &pts) {
    const int n = pts.size();
    if (n < 2) return {};

    QPainterPath cur;
    cur.moveTo(pts[0]);

    for (int i = 0; i < n - 1; ++i) {
        const QPointF p0 = pts[qMax(i - 1, 0)];
        const QPointF p1 = pts[i];
        const QPointF p2 = pts[i + 1];
        const QPointF p3 = pts[qMin(i + 2, n - 1)];

        cur.cubicTo(
            p1 + (p2 - p0) / 6.0,
            p2 - (p3 - p1) / 6.0,
            p2
        );
    }

    return cur;
}

class AxonItem : public QGraphicsPathItem, public UIComponent {
    AxonData data_;
    QPen pen_{QColorConstants::Green, UIConfig::axon_width};

public:
    explicit AxonItem(UIStorage &storage, const AxonData &data) : UIComponent(storage), data_(data) {
        setZValue(UIConfig::axon_z);
        setFlag(ItemUsesExtendedStyleOption);        // нужно, чтобы работал exposedRect
        setAcceptedMouseButtons(Qt::NoButton);       // не считать попадания мышью по пути

        setPen(pen_);
    }

    void UIUpdate() override {
        QPainterPath cur;

        for (auto &node : data_.nodes) {
            QPointF from, to;

            // set from
            if (node.prev_node == -1) from = storage_.getNeuron(data_.neuron)->pos();
            else from = data_.nodes.at(node.prev_node).pos;

            // set to
            to = node.pos;

            cur.moveTo(from);
            cur.lineTo(to);

            if (!node.synaps.empty()) {
                cur.moveTo(to);
                auto *synaps = storage_.getSynaps(node.synaps);
                cur.lineTo(synaps->pos());
            }
        }

        setPath(cur);
    }

    void setData(Data *d) override {
        if (const auto *data = dynamic_cast<AxonData *>(d))
            data_ = *data;
        else my_assert(false);
    }
};