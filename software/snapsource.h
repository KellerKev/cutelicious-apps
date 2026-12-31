#pragma once

#include "catalog.h"

#include <QObject>

// Which snaps exist: from snapd, or made up for demos and tests.
// The snap store is too large to list, so it is searched instead.
class SnapSource : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;
    virtual void refresh() = 0;                    // answers with installed(), unless snapd is missing
    virtual void search(const QString &query) = 0; // always answers with found()

Q_SIGNALS:
    void installed(const QList<App> &snaps);
    void found(const QString &query, const QList<App> &snaps);
};
