#include "dsa_types.h"

void dsa_print_json_string(const char *s) {
    putchar('"');
    if (s) {
        for (const unsigned char *p = (const unsigned char *)s; *p != '\0'; ++p) {
            unsigned char c = *p;
            switch (c) {
                case '"':  fputs("\\\"", stdout); break;
                case '\\': fputs("\\\\", stdout); break;
                case '\b': fputs("\\b", stdout);  break;
                case '\f': fputs("\\f", stdout);  break;
                case '\n': fputs("\\n", stdout);  break;
                case '\r': fputs("\\r", stdout);  break;
                case '\t': fputs("\\t", stdout);  break;
                default:
                    if (c < 0x20) {
                        printf("\\u%04x", (unsigned int)c);
                    } else {
                        putchar((int)c);
                    }
                    break;
            }
        }
    }
    putchar('"');
}

void dsa_print_json_error(const char *message) {
    fputs("{\"ok\":false,\"error\":", stdout);
    dsa_print_json_string(message ? message : "Unknown C engine error");
    fputs("}\n", stdout);
}
