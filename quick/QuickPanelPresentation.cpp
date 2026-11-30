// input: Qt logical work area and installed font-family names.
// output: Presentation geometry and font-family policy.
// pos: Pure Quick presentation helpers.
// update: Keep quick/README.md in sync.
#include "QuickPanelPresentation.h"

QRect QuickPanelPresentation::bottomPanelGeometry(const QRect &available,int preferredHeight) {
    if(available.isEmpty()) return {};
    const int margin=qMin(16,qMin((available.width()-1)/2,(available.height()-1)/2));
    const int height=qBound(1,preferredHeight,available.height()-2*margin);
    return QRect(available.x()+margin,available.y()+available.height()-margin-height,
                 available.width()-2*margin,height);
}
QString QuickPanelPresentation::chooseQuickUiFontFamily(const QStringList &available,const QString &fallback) {
    const QStringList preferred={QStringLiteral("PingFang SC"),QStringLiteral("苹方-简"),
        QStringLiteral("PingFang TC"),QStringLiteral("苹方-繁"),QStringLiteral("PingFang HK"),
        QStringLiteral("苹方-港"),QStringLiteral("苹方 常规"),QStringLiteral("PingFang")};
    for(const auto &candidate:preferred) {
        for(const auto &installed:available) {
            if(installed.compare(candidate,Qt::CaseInsensitive)==0) return installed;
        }
    }
    for(const auto &installed:available) {
        if(installed.compare(fallback,Qt::CaseInsensitive)==0) return installed;
    }
    return available.value(0);
}
