#pragma once

#include <my_unordered_map.h>
#include <QProxyStyle>

class AppStyle : public QProxyStyle {
    my::unordered_map<PixelMetric, int> sizes = {
        {PM_ToolBarIconSize, 28}
    };
public:
    int pixelMetric(
        PixelMetric metric,
        const QStyleOption *option,
        const QWidget *widget
    ) const override {
        if (sizes.contains(metric)) return sizes.at(metric);
        return QProxyStyle::pixelMetric(metric, option, widget);
    }
};