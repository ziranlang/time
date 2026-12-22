#ifndef ZIRAN_ZONE_H
#define ZIRAN_ZONE_H

/* Local wall-clock resolution against a time zone's offset function. The
 * caller supplies the offset in seconds east of UTC at a UTC instant, for
 * example from the host's zone database; the policy here is portable. All
 * times are seconds since 1970-01-01, local ones counted as if they were UTC. */
typedef double (*ZiranZoneOffset)(void *context, double utc);

/* Finds the UTC instants whose local time is `local`, considering the offsets
 * in effect one day before and after. Returns 2 for a repeated wall time
 * (a fold), 1 for an ordinary time and 0 for a skipped one (a gap). The
 * earliest and latest instants are set when the count is nonzero. */
static inline int ziran_zone_instants(double local, ZiranZoneOffset offset,
                                      void *context, double *earliest, double *latest) {
  double before = offset(context, local - 86400),
         after = offset(context, local + 86400);
  double first = local - before, second = local - after;
  int count = 0;
  /* No zone has ever changed its offset and changed it back within the two days
   * between the probes; the shortest such time in the zone database is four. */
  if (before == after) {
    *earliest = *latest = first;
    return 1;
  }
  if (offset(context, first) == before) {
    *earliest = *latest = first;
    count = 1;
  }
  if (offset(context, second) == after) {
    if (!count || second < *earliest) {
      *earliest = second;
    }
    if (!count || second > *latest) {
      *latest = second;
    }
    count++;
  }
  return count;
}

/* The instant for a local time under the ECMAScript and Temporal
 * "compatible" rule: a repeated wall time takes its earlier instant and a
 * skipped one keeps the offset in effect before the transition, which moves
 * the wall time forward by the length of the gap. */
static inline double ziran_zone_compatible(double local, ZiranZoneOffset offset,
                                           void *context) {
  double earliest, latest;
  if (ziran_zone_instants(local, offset, context, &earliest, &latest)) {
    return earliest;
  }
  return local - offset(context, local - 86400);
}
#endif
