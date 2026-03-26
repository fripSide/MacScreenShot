

### 说明

hello进程在vscode中调用，有截图权限。
```
# ./hello
```

另一个shell中，运行 hook_hello.py，shell没有截图权限。看能否截图
```# 
python3 hook_hello.py
```

测试成功, libsc.jpg截图成功：
```
[hook] Hooked hello!f at 0x104ad4460
[call] Calling libsc.dylib!screenshot at 0x105110408
[call] screenshot() finished
```