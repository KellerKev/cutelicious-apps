#pragma once

#include "snapd.h"
#include "snapsource.h"

class SnapStore : public SnapSource
{
    Q_OBJECT

public:
    explicit SnapStore(Snapd *snapd, QObject *parent = nullptr);
    void refresh() override;
    void search(const QString &query) override;

private:
    Snapd *m_snapd;
};
