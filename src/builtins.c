/* Ortak: builtin tablosu. Yeni komut eklerken sadece buraya satir ekleyin. */
#include <string.h>
#include "builtins.h"
#include "dir_manager.h"
#include "file_ops.h"

static const struct {
    const char *name;
    builtin_fn fn;
} table[] = {
    { "myls",        builtin_myls        },
    { "mydu",        builtin_mydu        },
    { "mylink",      builtin_mylink      },
    { "mysymlink",   builtin_mysymlink   },
    { "myreadlink",  builtin_myreadlink  },
    { "mychmod",     builtin_mychmod     },
    { "myumask",     builtin_myumask     },
    { "myunlink",    builtin_myunlink    },
    { "mycat_bench", builtin_mycat_bench },
};

builtin_fn builtin_lookup(const char *name)
{
    for (size_t i = 0; i < sizeof table / sizeof table[0]; i++)
        if (strcmp(table[i].name, name) == 0)
            return table[i].fn;
    return NULL;
}
