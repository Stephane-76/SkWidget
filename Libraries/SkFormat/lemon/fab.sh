rm  SkLemonFormat.cpp
lemon -l SkLemonFormat.y 
mv SkLemonFormat.c SkLemonFormat.cpp
cp SkLemonFormat.cpp ../source
cp SkLemonFormat.h ../include
