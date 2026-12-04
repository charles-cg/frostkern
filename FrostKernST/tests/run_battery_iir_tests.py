#!/usr/bin/env python3
"""Battery and IIR production code with host fake HAL/SDK; no board flashing."""
from pathlib import Path
import importlib.util,subprocess,tempfile,os
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('pipeline',ROOT/'tests/run_sensor_zigbee_tests.py')
pipeline=importlib.util.module_from_spec(spec);spec.loader.exec_module(pipeline)
def run(args):
    subprocess.run([str(x) for x in args],cwd=ROOT,check=True,
                   env={**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})
def main():
    flags=['gcc','-std=c11','-g','-Wall','-Wextra','-Werror','-pedantic',
           '-fsanitize=address,undefined','-fno-omit-frame-pointer']
    includes=['-Itests/integration/fakes','-Itests/integration','-ICore/Inc']
    with tempfile.TemporaryDirectory(prefix='frostkern-battery-') as d:
        p=Path(d)
        run(flags+['-ICore/Inc','-DAPP_BATTERY_SERIES_CELLS=4',
                   'tests/test_battery_math.c','-o',p/'math']);run([p/'math'])
        run(flags+includes+['-DROLE_SLAVE=1','tests/integration/fake_rtos.c',
            'Core/Src/app_ipc.c','tests/test_battery_iir_sensor.c','-lm','-o',p/'sensor'])
        run([p/'sensor'])
        source=(ROOT/'STM32_WPAN/App/app_zigbee_battery.c').read_text()
        for label,name in [('callback','APP_ZIGBEE_BatteryReport'),('now','APP_ZIGBEE_ReportRetryNowMs'),
                           ('config_callback','APP_ZIGBEE_BatteryReportConfigCallback'),
                           ('send_config','APP_ZIGBEE_SendBatteryReportConfig'),
                           ('endpoint','APP_ZIGBEE_ConfigBatteryEndpoint'),('update','APP_ZIGBEE_UpdateBattery'),
                           ('configure','APP_ZIGBEE_ConfigureBatteryReports'),('retries','APP_ZIGBEE_ProcessBatteryReportRetries')]:
            (p/f'battery_{label}.inc').write_text(pipeline.function(source,name))
        for role in ['MASTER','SLAVE']:
            run(flags+includes+['-DROLE_'+role+'=1','-I'+str(p),
                'tests/integration/fake_rtos.c','Core/Src/app_ipc.c',
                'Core/Src/app_zb_report_retry.c','tests/test_battery_sdk.c','-o',p/role])
            run([p/role])
    pipeline.main()
    print('PASS battery and IIR host integration; full CubeIDE/Arduino builds and physical measurements remain required.')
if __name__=='__main__':main()
