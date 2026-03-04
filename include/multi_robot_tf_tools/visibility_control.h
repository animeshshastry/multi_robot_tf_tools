#ifndef MULTIROBOT_TF__VISIBILITY_CONTROL_H_
#define MULTIROBOT_TF__VISIBILITY_CONTROL_H_
#if defined _WIN32 || defined __CYGWIN__
#ifdef __GNUC__
   #define MULTIROBOT_TF_EXPORT __attribute__ ((dllexport))
   #define MULTIROBOT_TF_IMPORT __attribute__ ((dllimport))
#else
   #define MULTIROBOT_TF_EXPORT __declspec(dllexport)
   #define MULTIROBOT_TF_IMPORT __declspec(dllimport)
#endif
#ifdef MULTIROBOT_TF_BUILDING_LIBRARY
   #define MULTIROBOT_TF_PUBLIC MULTIROBOT_TF_EXPORT
#else
   #define MULTIROBOT_TF_PUBLIC MULTIROBOT_TF_IMPORT
#endif
#define MULTIROBOT_TF_PUBLIC_TYPE MULTIROBOT_TF_PUBLIC
#define MULTIROBOT_TF_LOCAL
#else
 // Linux visibility settings
#define MULTIROBOT_TF_PUBLIC_TYPE
#endif
#endif  // MULTIROBOT_TF__VISIBILITY_CONTROL_H_