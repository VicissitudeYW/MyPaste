# tests/windows/

Windows 平台专项测试套件，覆盖隔离运行配置、粘贴焦点与受控接收端握手。

## 测试目标
- `profile_tests`：验证 `--test-profile` 隔离配置与退役模式拦截。
- `receiver_handshake_tests` / `paste_focus_tests`：验证受控粘贴接收端协议与前台焦点恢复逻辑。
