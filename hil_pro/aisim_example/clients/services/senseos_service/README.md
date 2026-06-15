# Senseos HTTP Service

实现 HTTP 封装 senseos 的 Python 服务，并添加 systemd 单元文件。 

**senseos当前仅在 mp 分支上包含**

## 安装
将当前目录拷贝到目标机器上，进入到当前目录，然后执行 `./install.sh` 等待安装完成。 

### 本地调试

进入到当前目录，直接执行：

```bash
python3 senseos_service.py
```

## 接口说明

### POST /fm

JSON 说明
- id: 故障 ID,AlarmID（必填）
- obj:故障对象,AlarmObj（必填）
- status:  0 恢复，1 产生
- period: 可选，周期（毫秒），用于周期性的生成故障

单次注入示例：
```bash
curl -s -X POST http://172.16.30.42:8765/fm \
  -H 'Content-Type: application/json' \
  -d '{"id":1000,"obj":1,"status":1}'
```
周期注入示例（与截图一致风格）：
```bash
curl -s -X POST http://172.16.30.42:8765/fm \
  -H 'Content-Type: application/json' \
  -d '{"id":1000,"obj":1,"period":1000}'
```

