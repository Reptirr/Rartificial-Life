#pragma once

#include <Brain.h>
#include <Dendrite.h>
#include <QGraphicsView>
#include <QOpenGLWidget>
#include <QThread>
#include <QTimer>
#include <QWheelEvent>
#include <Storage.h>
#include <UIBatcher.h>
#include <UIMapper.h>
#include <Uuid.h>

class BrainView : public QGraphicsView {
    QGraphicsScene *scene_ = new QGraphicsScene(this);
    Storage *storage_;
    UIStorage ui_storage_{};
    UIController controller_{ui_storage_, scene_};
    UIBatcher batcher_{controller_, ui_storage_};
    UIMapper mapper_{1000, 1000};
    Brain *brain_{};

    QTimer ui_timer_;

    void fitAll() {
        fitInView(QRectF(-width(), -height(), width()*2, height()*2), Qt::IgnoreAspectRatio);
        baseScale = transform().m11();
    }
    bool autoFit = true;
    double baseScale = 1.0;

protected:
    void wheelEvent(QWheelEvent* e) override {
        autoFit = false;

        const double factor = e->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15;

        // ограничение зума относительно "вписано целиком"
        double next = transform().m11() * factor;
        if (next < baseScale * 0.0005 || next > baseScale * 100) return;

        // зум к курсору (работает и когда скроллбаров нет)
        QPointF before = mapToScene(e->position().toPoint());
        scale(factor, factor);
        QPointF after = mapToScene(e->position().toPoint());
        translate(after.x() - before.x(), after.y() - before.y());
    }
    void resizeEvent(QResizeEvent* e) override {
        QGraphicsView::resizeEvent(e);
        if (autoFit) fitAll();
    }
    void showEvent(QShowEvent* e) override {
        QGraphicsView::showEvent(e);
        if (autoFit) fitAll();
    }
    void mouseDoubleClickEvent(QMouseEvent* e) override {
        // двойной клик по пустому месту: сброс зума
        autoFit = true;
        fitAll();
        QGraphicsView::mouseDoubleClickEvent(e);
    }
    void keyPressEvent(QKeyEvent *event) override {
        if (event->key() == Qt::Key_Control) {
            ui_storage_.setState(UIState::IMPULSE);
            std::cout << "start ctrl" << std::endl;
            viewport()->update();
        }
        else if (event->key() == Qt::Key_Alt) {
            ui_storage_.setState(UIState::SUM);
            std::cout << "start alt" << std::endl;
            viewport()->update();
        }

        QGraphicsView::keyPressEvent(event);
    }
    void keyReleaseEvent(QKeyEvent *event) override {
        if (event->key() == Qt::Key_Control) {
            ui_storage_.setState(UIState::DEFAULT);
            std::cout << "finish ctrl" << std::endl;
            viewport()->update();
        }
        else if (event->key() == Qt::Key_Alt) {
            ui_storage_.setState(UIState::DEFAULT);
            std::cout << "finish alt" << std::endl;
            viewport()->update();
        }

        QGraphicsView::keyReleaseEvent(event);
    }
    void focusOutEvent(QFocusEvent *event) override {
        ui_storage_.setState(UIState::DEFAULT);
        std::cout << "focus out" << std::endl;
        viewport()->update();
        QGraphicsView::focusOutEvent(event);
    }
    void focusInEvent(QFocusEvent *event) override {
        std::cout << "focus in" << std::endl;
        QGraphicsView::focusInEvent(event);
    }

public:
    explicit BrainView(QWidget *parent)
        : QGraphicsView(parent){
        setTransformationAnchor(AnchorUnderMouse);
        setResizeAnchor(AnchorViewCenter);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setDragMode(ScrollHandDrag);
        setOptimizationFlags(DontSavePainterState
                             | DontAdjustForAntialiasing);
        scene_->setItemIndexMethod(QGraphicsScene::NoIndex);

        // сглаживание
        setViewport(new QOpenGLWidget);
        setViewportUpdateMode(FullViewportUpdate);
        setRenderHint(QPainter::Antialiasing);

        setBackgroundBrush(QColorConstants::White);

        setScene(scene_);

        connect(&ui_timer_, &QTimer::timeout, [&] {
            batcher_.applyBatch();
        });
        ui_timer_.start(1000/30); // 30 fps
    }

    void connectWithBrain(Brain *brain) {
        brain_ = brain;
        storage_ = &brain_->getStorage();

        brain->setCreateCallback([&](const Uuid &s) { this->onCreate(s); });
        brain->setUpdateCallback([&](const Uuid &s) { this->onUpdate(s); });
    }

    void onCreate(const Uuid &id) {
        if (auto *neuron = storage_->get<Neuron>(id)) {
            // тут особый случай: надо заявить еще и аксон с дендритом(если не инпут)
            auto *dendrite = storage_->get<Dendrite>(neuron->getDendrite()); // when there is input neuron it is null
            auto *axon = storage_->get<Axon>(neuron->getAxon());

            batcher_.onCreate(
                id,
                mapper_.convertNeuron(neuron)
            );
            if (neuron->getType() != NeuronType::INPUT) { // because input neuron does not have dendrite
                batcher_.onCreate(
                    neuron->getDendrite(),
                    mapper_.convertDendrite(dendrite)
                );
            }
            batcher_.onCreate(
                neuron->getAxon(),
                mapper_.convertAxon(axon)
            );
        } else if (auto *synaps = storage_->get<Synaps>(id)) {
            batcher_.onCreate(id, mapper_.convertSynaps(synaps));
        } else if (auto *protein = storage_->get<Protein>(id)) {
            batcher_.onCreate(id, mapper_.convertProtein(protein));
        } else {
            my_assert(false);
        }
    }
    void onUpdate(const Uuid &id) {
        std::unique_ptr<Data> data;

        if (auto *neuron = storage_->get<Neuron>(id)) {
            data = mapper_.convertNeuron(neuron);
        } else if (auto *axon = storage_->get<Axon>(id)) {
            data = mapper_.convertAxon(axon);
        } else if (auto *dendrite = storage_->get<Dendrite>(id)) {
            data = mapper_.convertDendrite(dendrite);
        } else if (auto *synaps = storage_->get<Synaps>(id)) {
            data = mapper_.convertSynaps(synaps);
        } else if (auto *protein = storage_->get<Protein>(id)) {
            data = mapper_.convertProtein(protein);
        } else {
            // fallback
            return;
        }

        batcher_.onUpdate(id, std::move(data));
    }

    ~BrainView() override {
        if (brain_)
            brain_->resetCallbacks();
    }
};
