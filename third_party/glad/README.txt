GLAD (OpenGL loader) - optional manual step
===========================================

CMake already tries to generate GLAD for you (needs Python 3 and git). If that fails, or you are offline:

1. Open https://glad.dav1d.de
2. Language: C/C++   Specification: OpenGL   API gl: Version 3.3   Profile: Core
   Tick "Generate a loader", then press GENERATE.
3. Unzip the result into this folder so you end up with:

   third_party/glad/include/glad/glad.h
   third_party/glad/include/KHR/khrplatform.h
   third_party/glad/src/glad.c

CMake detects src/glad.c automatically and uses it instead of generating GLAD.
