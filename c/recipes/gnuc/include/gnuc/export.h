#ifndef EXPORT_H
#define EXPORT_H

#ifndef GNUC_STATIC_DEFINE
    #include <gnuc/export_shared.h>
#else
    #include <gnuc/export_static.h>
#endif // #ifndef GNUC_STATIC_DEFINE

#endif // #ifndef EXPORT_H
