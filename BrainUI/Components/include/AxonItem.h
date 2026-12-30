#pragma once
#include <NeuronItem.h>
#include <SynapsItem.h>
#include <UIComponent.h>
#include <QStyleOption>


class AxonItem : public QGraphicsPathItem, public UIComponent {
    AxonData data_;
    QPen pen_{QColorConstants::Green, UIConfig::axon_width};

    // for impulse
    uint last_spikes{};

    // for sum
    uint last_abs_spikes{};

public:
    explicit AxonItem(UIStorage &storage, const AxonData &data) : UIComponent(storage), data_(data) {
        setZValue(UIConfig::axon_z);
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

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override {
        auto abs_spikes = storage_.getNeuron(data_.neuron)->getAbsSpikes();

        if (storage_.getState() == UIState::DEFAULT) {
            last_abs_spikes = abs_spikes;

            auto b = pen_.brush();
            auto c = b.color();
            c = QColorConstants::Green;
            b.setColor(c);
            pen_.setBrush(b);
            painter->setPen(pen_);
        }
        else if (storage_.getState() == UIState::IMPULSE) {
            last_abs_spikes = abs_spikes;

            auto delta = abs_spikes - last_spikes;
            last_spikes = abs_spikes;
            constexpr double max_spikes = 10;
            auto ctrl_force = std::min(1.0, delta / std::max(1.0, max_spikes));

            QBrush b = pen_.brush();
            QColor c = b.color();
            c.setRedF(ctrl_force);
            c.setGreenF(ctrl_force);
            c.setBlueF(0);
            b.setColor(c);
            pen_.setBrush(b);
            painter->setPen(pen_);
        }
        else if (storage_.getState() == UIState::SUM) {
            auto delta = abs_spikes - last_abs_spikes;

            last_spikes = abs_spikes;
            constexpr double max_spikes = 100;
            auto ctrl_force = std::min(1.0, delta / std::max(1.0, max_spikes));

            QBrush b = pen_.brush();
            QColor c = b.color();
            c.setRedF(ctrl_force);
            c.setGreenF(ctrl_force);
            c.setBlueF(0);
            b.setColor(c);
            pen_.setBrush(b);
            painter->setPen(pen_);
        }

        painter->drawPath(path());
    }

    void setData(Data *d) override {
        if (const auto *data = dynamic_cast<AxonData *>(d))
            data_ = *data;
        else my_assert(false);
    }
};