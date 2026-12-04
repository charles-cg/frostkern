################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
C:/Users/ximef/Desktop/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Projects/Common/WPAN/Modules/SerialCmdInterpreter/serial_cmd_interpreter.c 

OBJS += \
./Common/WPAN/Modules/SerialCmdInterpreter/serial_cmd_interpreter.o 

C_DEPS += \
./Common/WPAN/Modules/SerialCmdInterpreter/serial_cmd_interpreter.d 


# Each subdirectory must supply rules for building sources it contributes
Common/WPAN/Modules/SerialCmdInterpreter/serial_cmd_interpreter.o: C:/Users/ximef/Desktop/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Projects/Common/WPAN/Modules/SerialCmdInterpreter/serial_cmd_interpreter.c Common/WPAN/Modules/SerialCmdInterpreter/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DUSE_FULL_LL_DRIVER -DPHY_40nm_3_00_a -DMAC -DMAC_LAYER -DDISABLE_RFTS_EXT_EVNT_HNDLR=1 -DUSE_HAL_DRIVER -DSTM32WBA55xx -c -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"Common/WPAN/Modules/SerialCmdInterpreter/serial_cmd_interpreter.d" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@" @"Common/WPAN/Modules/SerialCmdInterpreter/serial_cmd_interpreter.c_includes.args"

clean: clean-Common-2f-WPAN-2f-Modules-2f-SerialCmdInterpreter

clean-Common-2f-WPAN-2f-Modules-2f-SerialCmdInterpreter:
	-$(RM) ./Common/WPAN/Modules/SerialCmdInterpreter/serial_cmd_interpreter.cyclo ./Common/WPAN/Modules/SerialCmdInterpreter/serial_cmd_interpreter.d ./Common/WPAN/Modules/SerialCmdInterpreter/serial_cmd_interpreter.o ./Common/WPAN/Modules/SerialCmdInterpreter/serial_cmd_interpreter.su

.PHONY: clean-Common-2f-WPAN-2f-Modules-2f-SerialCmdInterpreter

