################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../STM32_WPAN/Target/linklayer_plat.c \
../STM32_WPAN/Target/ll_sys_if.c \
../STM32_WPAN/Target/mac_sys_if.c \
../STM32_WPAN/Target/power_table.c \
../STM32_WPAN/Target/zigbee_plat.c \
../STM32_WPAN/Target/zigbee_sys_if.c 

OBJS += \
./STM32_WPAN/Target/linklayer_plat.o \
./STM32_WPAN/Target/ll_sys_if.o \
./STM32_WPAN/Target/mac_sys_if.o \
./STM32_WPAN/Target/power_table.o \
./STM32_WPAN/Target/zigbee_plat.o \
./STM32_WPAN/Target/zigbee_sys_if.o 

C_DEPS += \
./STM32_WPAN/Target/linklayer_plat.d \
./STM32_WPAN/Target/ll_sys_if.d \
./STM32_WPAN/Target/mac_sys_if.d \
./STM32_WPAN/Target/power_table.d \
./STM32_WPAN/Target/zigbee_plat.d \
./STM32_WPAN/Target/zigbee_sys_if.d 


# Each subdirectory must supply rules for building sources it contributes
STM32_WPAN/Target/%.o STM32_WPAN/Target/%.su STM32_WPAN/Target/%.cyclo: ../STM32_WPAN/Target/%.c STM32_WPAN/Target/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DUSE_FULL_LL_DRIVER -DPHY_40nm_3_00_a -DMAC -DMAC_LAYER -DDISABLE_RFTS_EXT_EVNT_HNDLR=1 -DUSE_HAL_DRIVER -DSTM32WBA55xx -c -I../Core/Inc -I../System/Interfaces -I../System/Config -I../System/Config/Log -I../System/Config/LowPower -I../System/Config/Debug_GPIO -I../System/Config/CRC_Ctrl -I../STM32_WPAN/Target -I../STM32_WPAN/App -I../C:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/link_layer/ll_cmd_lib/porting -I../C:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/link_layer/ll_cmd_lib/src/shrd_utils/inc -I../C:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/zigbee/clusters/se -I../C:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/zigbee/include/zgp -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/zigbee/stack -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/zigbee/stack/port -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Drivers/STM32WBAxx_HAL_Driver/Inc -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Drivers/STM32WBAxx_HAL_Driver/Inc/Legacy -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Utilities/trace/adv_trace -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Projects/Common/WPAN/Interfaces -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Projects/Common/WPAN/Modules -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Projects/Common/WPAN/Modules/BasicAES -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Projects/Common/WPAN/Modules/Log -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Projects/Common/WPAN/Modules/RTDebug -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Projects/Common/WPAN/Modules/SerialCmdInterpreter -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Utilities/misc -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Utilities/tim_serv -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Utilities/lpm/tiny_lpm -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/link_layer/ll_cmd_lib/config/ieee_15_4_basic -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Drivers/CMSIS/Device/ST/STM32WBAxx/Include -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/link_layer/ll_cmd_lib/inc -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/link_layer/ll_cmd_lib/inc/_40nm_reg_files -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/link_layer/ll_cmd_lib/inc/ot_inc -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/link_layer/ll_sys/inc -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/mac_802_15_4/core/inc -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/zigbee/include -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/zigbee/include/zcl -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/zigbee/include/zcl/general -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/zigbee/include/zcl/key -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/zigbee/include/zcl/se -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/zigbee/include/zcl/security -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/zigbee/include/zcl/zd -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/zigbee/stack/port/mac -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Middlewares/ST/STM32_WPAN/zigbee/stack/port/stm32wba -IC:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Drivers/CMSIS/Include -IC:/Users/ximef/STM32Cube/Repository//Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/include/ -IC:/Users/ximef/STM32Cube/Repository//Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM33_NTZ/non_secure/ -IC:/Users/ximef/STM32Cube/Repository//Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2/ -IC:/Users/ximef/STM32Cube/Repository//Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Drivers/CMSIS/RTOS2/Include/ -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-STM32_WPAN-2f-Target

clean-STM32_WPAN-2f-Target:
	-$(RM) ./STM32_WPAN/Target/linklayer_plat.cyclo ./STM32_WPAN/Target/linklayer_plat.d ./STM32_WPAN/Target/linklayer_plat.o ./STM32_WPAN/Target/linklayer_plat.su ./STM32_WPAN/Target/ll_sys_if.cyclo ./STM32_WPAN/Target/ll_sys_if.d ./STM32_WPAN/Target/ll_sys_if.o ./STM32_WPAN/Target/ll_sys_if.su ./STM32_WPAN/Target/mac_sys_if.cyclo ./STM32_WPAN/Target/mac_sys_if.d ./STM32_WPAN/Target/mac_sys_if.o ./STM32_WPAN/Target/mac_sys_if.su ./STM32_WPAN/Target/power_table.cyclo ./STM32_WPAN/Target/power_table.d ./STM32_WPAN/Target/power_table.o ./STM32_WPAN/Target/power_table.su ./STM32_WPAN/Target/zigbee_plat.cyclo ./STM32_WPAN/Target/zigbee_plat.d ./STM32_WPAN/Target/zigbee_plat.o ./STM32_WPAN/Target/zigbee_plat.su ./STM32_WPAN/Target/zigbee_sys_if.cyclo ./STM32_WPAN/Target/zigbee_sys_if.d ./STM32_WPAN/Target/zigbee_sys_if.o ./STM32_WPAN/Target/zigbee_sys_if.su

.PHONY: clean-STM32_WPAN-2f-Target

