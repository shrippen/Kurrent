#include "digest.h"

namespace
{
constexpr int kMinutesPerHour = 60;
}

namespace Digest
{

Decision decide(const QDateTime &now, int minuteOfDay, const QDate &lastDay)
{
    const QTime time = now.time();
    if (time.hour() * kMinutesPerHour + time.minute() < minuteOfDay) {
        return Decision::Wait;
    }

    // "Tomorrow": the clock was set back or we travelled west after today's summary.
    const QDate today = now.date();
    if (lastDay == today || lastDay == today.addDays(1)) {
        return Decision::Wait;
    }

    return Decision::Send;
}

} // namespace Digest
