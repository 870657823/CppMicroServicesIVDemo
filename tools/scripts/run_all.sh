#!/usr/bin/env bash
# ============================================================================
# run_all.sh —— 全场景回归验证
# 用法（Git Bash）:
#   bash scripts/run_all.sh [host.exe 路径]
# 默认 host 路径: build/bin/Debug/host.exe
# 每个场景用 stdin 脚本驱动 host，然后断言输出中的关键中文子串。
# ============================================================================
set -u
cd "$(dirname "$0")/../.."

HOST="${1:-build/bin/Debug/host.exe}"
OUT="$(mktemp -d)"
pass=0; fail=0

# run_case <场景名> <脚本> <期望子串...>
run_case() {
  local name="$1"; shift
  local script="$1"; shift
  if ! "$HOST" < "tools/scripts/$script" > "$OUT/$name.log" 2>&1; then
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
run_case scenario_b     scenario_b.txt     "来自 GreeterProviderV2" "ranking=10" "服务下线"
run_case scenario_d     scenario_d.txt     "Updated 收到新配置" "晚上好" "[可配置]"
run_case scenario_events scenario_events.txt "事件·Bundle" "已停止" "服务注销中" "服务已注册"
run_case scenario_ds    scenario_ds.txt    "SCR 实例化" "[DS]" "SCR 销毁"
run_case regression_noprobs regression_noprobs.txt "ranking=<无>" "不带任何属性"
run_case scenario_commands scenario_commands.txt "未知命令: echo" "echo·来自插件" "greetall <名字>" "已注册命令"
run_case scenario_vehicle scenario_vehicle.txt "车速 ECU  : 在线" "80.0 km/h" "离线（降级运行）" "车速=在线 门锁=在线 空调=离线"
run_case scenario_vehicle_ota scenario_vehicle_ota.txt "新固件已激活: ClimateEcuV2" "固件 v2.0" "模式 auto"
run_case scenario_vehicle_config scenario_vehicle_config.txt "收到云端配置" "目标 20.0"
run_case scenario_vehicle_config2 scenario_vehicle_config2.txt "目标 18.0°C | 模式 auto" "目标 19.0°C | 模式 auto" "没有 pid=ClimateEcuV2"

# 日志场景：先清空 logs 目录保证计数断言确定；除控制台断言外还检查日志文件内容
rm -rf build/bin/Debug/logs
run_case scenario_log scenario_log.txt "当前日志级别" "立即生效"
LOGF=""
for f in build/bin/Debug/logs/*.log; do
  [ -f "$f" ] || continue
  # 当前日志文件名形如 cmsdemo.<hostname>.log（两段），归档带 .pid.日期时间 更多段
  base="$(basename "$f")"
  if [ "$(echo "$base" | tr -cd '.' | wc -c)" -eq 2 ]; then LOGF="$f"; fi
done
if [ -z "$LOGF" ]; then
  echo "FAIL  scenario_log 日志文件 —— 未找到 logs/cmsdemo.<主机名>.log"
  fail=$((fail+1))
else
  logfail=""
  grep -q "framework started" "$LOGF" || logfail="$logfail [framework started]"
  grep -q "hex frame: 48 65 6c 6c 6f 00 ff 10" "$LOGF" || logfail="$logfail [Hex]"
  grep -q "logdemo-worker" "$LOGF" || logfail="$logfail [线程名]"
  grep -qE "main\.cpp:[0-9]+" "$LOGF" || logfail="$logfail [文件:行号]"
  grep -qE "[0-9]{2}:[0-9]{2}:[0-9]{2}\.[0-9]{6} " "$LOGF" || logfail="$logfail [微秒时间戳]"
  # 动态级别证据：logdemo 跑了两次，error 级别期间 info 被过滤 → 文件中只出现一次
  [ "$(grep -c "logdemo info message" "$LOGF")" -eq 1 ] || logfail="$logfail [动态级别过滤]"
  # 框架/compendium 日志汇入（XLogService 路由生效）
  grep -q "logservice:0" "$LOGF" || logfail="$logfail [框架日志路由]"
  if [ -n "$logfail" ]; then
    echo "FAIL  scenario_log 日志文件 —— 缺少:$logfail"
    fail=$((fail+1))
  else
    echo "PASS  scenario_log 日志文件（$LOGF）"
    pass=$((pass+1))
  fi
fi

echo "----------------------------------------"
echo "结果: $pass PASS / $fail FAIL（日志目录: $OUT）"
[ "$fail" -eq 0 ]
