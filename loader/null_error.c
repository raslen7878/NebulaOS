/* null error reporting stub */
#include "null_loader.h"
#include "vgacon.h"

void null_report_error(const char* msg)
{
    vgacon_print("null_error: ");
    vgacon_print(msg);
    vgacon_print("\n");
}
