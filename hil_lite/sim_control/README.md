# HIL Lite

CAN + rscl topic 

rscl topics:

- `/perception/fusion/object`

- `/perception/nv_cameras/object`

- `/perception/fusionlane`

## 环境配置

该项目使用 poetry 管理配置和依赖，请在 python 全局环境（非虚拟环境）安装 poetry

```bash
pip install poetry
poetry config keyring.enabled false
```

### 常用指令

- 初始化 (根据配置文件安装所有依赖)，并将本项目安装到系统中
```bash
poetry install
```

- 激活虚拟环境
```bash
poetry shell
```

- 添加依赖
```bash
poetry add <package>
```
更多请参考 `poetry add --help`


- 生成 capnp 的 stub 文件，提供 IDE 智能提示
```bash
scripts/gen_proto_stub.sh
```

## 代码格式

提交代码前，请务必先格式化，项目已经配置了自动格式化工具。
切换到当前目录中，执行如下命令：

```bash
black .
```
