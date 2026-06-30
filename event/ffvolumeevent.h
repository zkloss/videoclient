#ifndef FFVOLUMEEVENT_H
#define FFVOLUMEEVENT_H

#include"ffevent.h"
class FFVolumeEvent : public FFEvent
{
public:
    FFVolumeEvent(FFPlayerContext* playerCtx,double volume_);

    virtual void work()override;

private:
    double volume;
};

#endif // FFVOLUMEEVENT_H
