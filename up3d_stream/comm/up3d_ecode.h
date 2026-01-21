#ifndef __UP3D_ERRORCODE_H__
#define __UP3D_ERRORCODE_H__

#define UP3D_E_OK           (0)     // Success
#define UP3D_E_FAIL         (-1)    // Failed / Generic error
#define UP3D_E_TIMEOUT      (-2)    // Operation timed out
#define UP3D_E_NOMEM        (-3)    // Out of memory
#define UP3D_E_INVALID      (-4)    // Invalid parameter or argument
#define UP3D_E_BUSY         (-5)    // Resource or device is busy
#define UP3D_E_NOT_SUPPORT  (-6)    // Operation not supported
#define UP3D_E_NORES        (-7)    // Resource not available
#define UP3D_E_IO           (-8)    // I/O error
	

typedef int UP3D_ECODE_t;

#endif /*__UP3D_ERRORCODE_H__*/