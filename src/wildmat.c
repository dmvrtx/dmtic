#define ABORT 0
#define FALSE 0
#define TRUE 1

    /* What character marks an inverted character class? */
#define NEGATE_CLASS            '^'
    /* Is "*" a common pattern? */
#define OPTIMIZE_JUST_STAR
    /* Do tar(1) matching rules, which ignore a trailing slash? */
#undef MATCH_TAR_PATTERN
/*
**  Match text and p, return TRUE, FALSE, or ABORT.
*/

static int DoMatch(char *text, char *p)
{
int    last;
int    matched;
int    reverse;
    for (; *p; text++, p++) {
        if (*text == '\0' && *p != '*') return ABORT;
        switch (*p) {
            case '\\': /* Literal match with following character. */
                    p++;
            default: /* FALLTHROUGH */
                    if (*text != *p) return FALSE;
                    continue;
            case '?': /* Match anything. */
                    continue;
            case '*':
                    /* Consecutive stars act just like one. */
                    while (*++p == '*') continue;
        /* Trailing star matches everything. */
                    if (*p == '\0')  return TRUE;

                    while (*text) {
                        if ((matched = DoMatch(text++, p)) != FALSE) {
                            return matched;
                        }
                    }
                    return ABORT;
            case '[':
                    reverse = p[1] == NEGATE_CLASS ? TRUE : FALSE;
                    if (reverse) p++; /* Inverted character class. */
                    p++;
                    matched = FALSE;
                        if (*p == *text)  matched = TRUE;
                    for (last = *p; *++p && *p != ']'; last = *p) {
                        /* This next line requires a good C compiler. */
                        if (*p == '-' && p[1] != ']'
                            ? *text <= *++p && *text >= last : *text == *p)
                            matched = TRUE;
                    }
                    if (matched == reverse) return FALSE;
                    continue;
        }
    }

#ifdef  MATCH_TAR_PATTERN
    if (*text == '/')
        return TRUE;
#endif  /* MATCH_TAR_PATTERN */

    return *text == '\0';
}


int wildmat(char *text, char *p)
{
    if (text==NULL) return(0);
    #ifdef  OPTIMIZE_JUST_STAR
    if (p[0] == '*' && p[1] == '\0')
        return TRUE;
    #endif  /* OPTIMIZE_JUST_STAR */
    return DoMatch(text, p) == TRUE;
}

