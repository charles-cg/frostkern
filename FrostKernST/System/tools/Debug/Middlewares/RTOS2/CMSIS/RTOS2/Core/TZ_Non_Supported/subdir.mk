################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2/cmsis_os2.c \
C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/croutine.c \
C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/event_groups.c \
C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/list.c \
C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM33_NTZ/non_secure/port.c \
C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM33_NTZ/non_secure/portasm.c \
C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/queue.c \
C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/stream_buffer.c \
C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/tasks.c \
C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/timers.c 

OBJS += \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/cmsis_os2.o \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/croutine.o \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/event_groups.o \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/list.o \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/port.o \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/portasm.o \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/queue.o \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/stream_buffer.o \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/tasks.o \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/timers.o 

C_DEPS += \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/cmsis_os2.d \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/croutine.d \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/event_groups.d \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/list.d \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/port.d \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/portasm.d \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/queue.d \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/stream_buffer.d \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/tasks.d \
./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/timers.d 


# Each subdirectory must supply rules for building sources it contributes
Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/cmsis_os2.o: C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2/cmsis_os2.c Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DUSE_FULL_LL_DRIVER -DPHY_40nm_3_00_a -DMAC -DMAC_LAYER -DDISABLE_RFTS_EXT_EVNT_HNDLR=1 -DUSE_HAL_DRIVER -DSTM32WBA55xx -c -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/cmsis_os2.d" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@" @"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/cmsis_os2.c_includes.args"
Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/croutine.o: C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/croutine.c Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DUSE_FULL_LL_DRIVER -DPHY_40nm_3_00_a -DMAC -DMAC_LAYER -DDISABLE_RFTS_EXT_EVNT_HNDLR=1 -DUSE_HAL_DRIVER -DSTM32WBA55xx -c -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/croutine.d" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@" @"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/croutine.c_includes.args"
Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/event_groups.o: C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/event_groups.c Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DUSE_FULL_LL_DRIVER -DPHY_40nm_3_00_a -DMAC -DMAC_LAYER -DDISABLE_RFTS_EXT_EVNT_HNDLR=1 -DUSE_HAL_DRIVER -DSTM32WBA55xx -c -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/event_groups.d" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@" @"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/event_groups.c_includes.args"
Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/list.o: C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/list.c Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DUSE_FULL_LL_DRIVER -DPHY_40nm_3_00_a -DMAC -DMAC_LAYER -DDISABLE_RFTS_EXT_EVNT_HNDLR=1 -DUSE_HAL_DRIVER -DSTM32WBA55xx -c -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/list.d" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@" @"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/list.c_includes.args"
Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/port.o: C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM33_NTZ/non_secure/port.c Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DUSE_FULL_LL_DRIVER -DPHY_40nm_3_00_a -DMAC -DMAC_LAYER -DDISABLE_RFTS_EXT_EVNT_HNDLR=1 -DUSE_HAL_DRIVER -DSTM32WBA55xx -c -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/port.d" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@" @"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/port.c_includes.args"
Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/portasm.o: C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM33_NTZ/non_secure/portasm.c Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DUSE_FULL_LL_DRIVER -DPHY_40nm_3_00_a -DMAC -DMAC_LAYER -DDISABLE_RFTS_EXT_EVNT_HNDLR=1 -DUSE_HAL_DRIVER -DSTM32WBA55xx -c -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/portasm.d" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@" @"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/portasm.c_includes.args"
Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/queue.o: C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/queue.c Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DUSE_FULL_LL_DRIVER -DPHY_40nm_3_00_a -DMAC -DMAC_LAYER -DDISABLE_RFTS_EXT_EVNT_HNDLR=1 -DUSE_HAL_DRIVER -DSTM32WBA55xx -c -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/queue.d" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@" @"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/queue.c_includes.args"
Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/stream_buffer.o: C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/stream_buffer.c Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DUSE_FULL_LL_DRIVER -DPHY_40nm_3_00_a -DMAC -DMAC_LAYER -DDISABLE_RFTS_EXT_EVNT_HNDLR=1 -DUSE_HAL_DRIVER -DSTM32WBA55xx -c -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/stream_buffer.d" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@" @"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/stream_buffer.c_includes.args"
Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/tasks.o: C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/tasks.c Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DUSE_FULL_LL_DRIVER -DPHY_40nm_3_00_a -DMAC -DMAC_LAYER -DDISABLE_RFTS_EXT_EVNT_HNDLR=1 -DUSE_HAL_DRIVER -DSTM32WBA55xx -c -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/tasks.d" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@" @"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/tasks.c_includes.args"
Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/timers.o: C:/Users/ximef/Desktop/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1/Middlewares/Third_Party/FreeRTOS/Source/timers.c Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DUSE_FULL_LL_DRIVER -DPHY_40nm_3_00_a -DMAC -DMAC_LAYER -DDISABLE_RFTS_EXT_EVNT_HNDLR=1 -DUSE_HAL_DRIVER -DSTM32WBA55xx -c -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/timers.d" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@" @"Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/timers.c_includes.args"

clean: clean-Middlewares-2f-RTOS2-2f-CMSIS-2f-RTOS2-2f-Core-2f-TZ_Non_Supported

clean-Middlewares-2f-RTOS2-2f-CMSIS-2f-RTOS2-2f-Core-2f-TZ_Non_Supported:
	-$(RM) ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/cmsis_os2.cyclo ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/cmsis_os2.d ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/cmsis_os2.o ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/cmsis_os2.su ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/croutine.cyclo ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/croutine.d ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/croutine.o ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/croutine.su ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/event_groups.cyclo ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/event_groups.d ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/event_groups.o ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/event_groups.su ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/list.cyclo ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/list.d ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/list.o ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/list.su ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/port.cyclo ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/port.d ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/port.o ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/port.su ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/portasm.cyclo ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/portasm.d ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/portasm.o ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/portasm.su ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/queue.cyclo ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/queue.d ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/queue.o ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/queue.su ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/stream_buffer.cyclo ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/stream_buffer.d ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/stream_buffer.o ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/stream_buffer.su ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/tasks.cyclo ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/tasks.d ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/tasks.o ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/tasks.su ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/timers.cyclo ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/timers.d ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/timers.o ./Middlewares/RTOS2/CMSIS/RTOS2/Core/TZ_Non_Supported/timers.su

.PHONY: clean-Middlewares-2f-RTOS2-2f-CMSIS-2f-RTOS2-2f-Core-2f-TZ_Non_Supported

