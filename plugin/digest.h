#pragma once

#include <QDate>
#include <QDateTime>

/** When the once-a-day morning summary is due. */
namespace Digest
{
enum class Decision { Wait, Send };

/**
 * `minuteOfDay` is the wanted time (480 = 08:00), `lastDay` the day of the last summary
 * (invalid: never). Compares local wall-clock time, so a late start, standby and daylight
 * saving need no special case: a time the clock skips is reached by the next one.
 */
Decision decide(const QDateTime &now, int minuteOfDay, const QDate &lastDay);
} // namespace Digest
