del %1.cpp
lemon %1.y 
ren %1.c %1.cpp
copy %1.cpp ..\source
copy %1.h ..\include
rem del %1.exe
rem cl %1.cpp   /EHsc
rem %1.exe
