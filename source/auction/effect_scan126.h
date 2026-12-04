#ifndef BTW_EFFECT_SCAN126_H
#define BTW_EFFECT_SCAN126_H

/* Pure effect-row scanner shared by the real preview and the craft GUI test.
 * Read at most the fixed stats buffer, including malformed/truncated text. */
#include "preview80.h"
#include "effect_labels95.h"

static inline unsigned btw_effect_scan126(const BAItem *item, BAEffect126 out[BA_EFFECT_MAX126])
{
    if (!item || !out) return 0;
    unsigned count=0;
    const char *limit=item->stats+sizeof(item->stats);
    for (const char *line=item->stats; line<limit && *line && count<BA_EFFECT_MAX126;) {
        const char *end=line;
        while (end<limit && *end && *end!='\n' && *end!='\r') ++end;
        if (end-line>=2 && line[0]=='#' && line[1]=='{') {
            const char *close=line+2;
            while (close<end && close-line<96 && *close!='}') ++close;
            if (close<end && close-line<96 && *close=='}') {
                size_t len=(size_t)(close-line)+1;
                for (unsigned i=0;i<143;++i) {
                    const char *label=apEffectLabels95[i];
                    if (strlen(label)==len && !memcmp(line,label,len)) {
                        out[count++]=(BAEffect126){(unsigned)(line-item->stats),i};break;
                    }
                }
            }
        }
        if (end==limit || !*end) break;
        line=end+1;
        if (*end=='\r' && line<limit && *line=='\n') ++line;
    }
    return count;
}
#endif
