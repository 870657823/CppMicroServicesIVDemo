#!/usr/bin/env bash
# ============================================================================
# run_all.sh —— 全场景回归验证
# 用法（Git Bash）:
#   bash scripts/run_all.sh [host.exe 路径]
# 默认 host 路径: build/bin/Debug/host.exe
# 每个场景用 stdin 脚本驱动 host，然后断言输出中的关键中文子串。
# ============================================================================
set -u
cd "$(dirname "$0")/.."

HOST="${1:-build/bin/Debug/host.exe}"
OUT="$(mktemp -d)"
pass=0; fail=0

# run_case <场景名> <脚本> <期望子串...>
run_case() {
  local name="$1"; shift
  local script="$1"; shift
  if ! "$HOST" < "scripts/$script" > "$OUT/$name.log" 2>&1; then
    echo "FAIL  $name —— host 进程异常退出（见 $OUT/$name.log）"
    fail=$((fail+1)); return
  fi
  local missing=""
  for s in "$@"; do
    grep -qF "$s" "$OUT/$name.log" || missing="$missing [$s]"
  done
  if [ -n "$missing" ]; then
    echo "FAIL  $name —— 缺少期望输出:$missing"
    fail=$((fail+1))
  else
    echo "PASS  $name"
    pass=$((pass+1))
  fi
}

echo "== 全场景回归（host: $HOST）=="

run_case smoke_t2       smoke_t2.txt       "CppMicroServices 热插拔" "configuration_admin" "活动(ACTIVE)"
run_case scenario_a     scenario_a.txt     "服务上线" "服务下线" "未找到问候服务" "来自 GreeterProvider V1"
run_case scenario_b     scenario_b.txt     "来自 GreeterProvider V2" "ranking=10" "服务下线"
run_case scenario_d     scenario_d.txt     "Updated 收到新配置" "晚上好" "[可配置]"
run_case scenario_events scenario_events.txt "事件·Bundle" "已停止" "服务注销中" "服务已注册"
run_case scenario_ds    scenario_ds.txt    "SCR 实例化" "[DS]" "SCR 销毁"
run_case regression_noprobs regression_noprobs.txt "ranking=<无>" "不带任何属性"
run_case scenario_commands scenario_commands.txt "未知命令: echo" "echo·来自插件" "greetall <名字>" "已注册命令"

echo "----------------------------------------"
echo "结果: $pass PASS / $fail FAIL（日志目录: $OUT）"
[ "$fail" -eq 0 ]
