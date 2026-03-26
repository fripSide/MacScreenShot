

### 说明

hello进程在vscode中调用，有截图权限。
```
# ./hello
```

另一个shell中，运行 hook_hello.py，shell没有截图权限。看能否截图
```# 
python3 hook_hello.py
```

目前测试失败：
```
[call] Calling libsc.dylib!screenshot at 0x106cb8408
could not create image from display
```