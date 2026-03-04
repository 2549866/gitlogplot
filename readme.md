## 简介
在使用git log观察项目版本时发现使用纯文本绘制的图形不是很清晰，这个项目使用SDL库来完成git版本树的绘制。

## 技术栈
C++17-核心开发语言

libgit2-Git仓库对象解析

SDL2-图形渲染与事件处理
##  运行效果
![运行效果](运行效果.png)

## 编译方法
使用了libgit2库和SDL2库，在编译时要注意连接这两个库，运行时需要提供dll文件。

编译命令 
```bash
g++ gitlogplot.cpp -o gitlogplot.exe -IC:/SDL2/include/SDL2 -IC:/libgit2/include -LC:/SDL2/lib -LC:/libgit2/Release -lmingw32 -lgit2 -lSDL2main -lSDL2
```
请把libgit2和SDL2的文件路径替换成正确的本地文件路径