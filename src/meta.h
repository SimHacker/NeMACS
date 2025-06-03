/* meta.h   chooses whether to use SJF's MetaPrefixChar
 *
 * Files that include meta.h:
 *    bindings.c compile.c emacs.c macros.c minibuf.c options.c
 *
 * Note: Take out the MLisp variable meta-prefix-character.
 */

#define NEW_META  FALSE

#if	NEW_META
#   define MetaKeyMapName	"META-prefix"
#else
#   define MetaKeyMapName	"ESC-prefix"
#endif
