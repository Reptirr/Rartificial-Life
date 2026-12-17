#pragma once
#include <qline.h>
#include <WorldStorage.h>
#include <Uuid.h>

class QPolygonF;
class QColor;

class SenseGetter {
    WorldStorage &storage_;
    double dt_;

    std::vector<QLineF> polygonEdges(const QPolygonF& poly) const;
    static QPointF pointByAzimuth(QPointF from, double azimuth, double dist);
    static QLineF rayByAzimuth(QPointF from, double azimuth, const double dist);

public:
    explicit SenseGetter(WorldStorage &storage, double dt)
        : storage_(storage), dt_(dt) {
    }


    std::vector<QColor> getVision(
        const Uuid &id,
        double fov,
        int rays,
        float maxDist, QColor default_color, const Uuid &exclude_obj
    ) const;

    /// between 0..1
    std::vector<double> getTouch(
        const Uuid &id,
        int num, double zero_force, double one_force
    ) const;
};
