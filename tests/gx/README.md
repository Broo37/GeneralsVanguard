# tests/gx

Small tests for GeneralsX headers that include nothing of the engine. Each `*.cpp` here is one program: exit code 0 means every check passed.

```bat
cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\button_names_core_test.cpp
button_names_core_test.exe
```

Any C++17 compiler works (`g++ -std=c++17 -I Core/GameEngine/Include ...`).
