/*
 * doc.h - Document loading and collection management
 */

#ifndef DOC_H
#define DOC_H

#include "common.h"

/*
 * Load documents listed in list_path (one filename per line, '#' and blank
 * lines are ignored) from dir into e->docs[].
 * Returns number of loaded documents, or -1 if list_path cannot be opened.
 */
int load_collection(Engine *e, const char *list_path, const char *dir);

#endif /* DOC_H */
