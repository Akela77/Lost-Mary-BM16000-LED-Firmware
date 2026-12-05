#ifndef SWITCH_H
#define SWITCH_H
#include <stdint.h>
#define SWITCH_MASK ((1u<<2)|(1u<<4))
/* Test: recognize stable changes without assuming a polarity or position.
 * A transition must settle for three frames. Accept any stable pattern
 * in test mode; original R1 does not establish input polarity. */
struct switch_state {unsigned stable, candidate, count;};
static unsigned switch_valid(unsigned raw){return raw==(1u<<2)||raw==(1u<<4);}
static unsigned switch_update(struct switch_state *s,unsigned raw){
    raw &= SWITCH_MASK;
    if(raw!=s->candidate){s->candidate=raw;s->count=1;return 0;}
    if(s->count<3u)++s->count;
    if(s->count!=3u||raw==s->stable)return 0;
    unsigned had=s->stable<=SWITCH_MASK;s->stable=raw;return had;
}
#endif
