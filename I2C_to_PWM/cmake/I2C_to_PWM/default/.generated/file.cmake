# The following variables contains the files used by the different stages of the build process.
set(I2C_to_PWM_default_default_XC8_FILE_TYPE_assemble)
set_source_files_properties(${I2C_to_PWM_default_default_XC8_FILE_TYPE_assemble} PROPERTIES LANGUAGE ASM)

# For assembly files, add "." to the include path for each file so that .include with a relative path works
foreach(source_file ${I2C_to_PWM_default_default_XC8_FILE_TYPE_assemble})
        set_source_files_properties(${source_file} PROPERTIES INCLUDE_DIRECTORIES "$<PATH:NORMAL_PATH,$<PATH:REMOVE_FILENAME,${source_file}>>")
endforeach()

set(I2C_to_PWM_default_default_XC8_FILE_TYPE_assemblePreprocess)
set_source_files_properties(${I2C_to_PWM_default_default_XC8_FILE_TYPE_assemblePreprocess} PROPERTIES LANGUAGE ASM)

# For assembly files, add "." to the include path for each file so that .include with a relative path works
foreach(source_file ${I2C_to_PWM_default_default_XC8_FILE_TYPE_assemblePreprocess})
        set_source_files_properties(${source_file} PROPERTIES INCLUDE_DIRECTORIES "$<PATH:NORMAL_PATH,$<PATH:REMOVE_FILENAME,${source_file}>>")
endforeach()

set(I2C_to_PWM_default_default_XC8_FILE_TYPE_compile
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../My_MCC_Config/mcc/main.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../My_MCC_Config/mcc/mcc_generated_files/i2c_client/src/mssp1.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../My_MCC_Config/mcc/mcc_generated_files/pwm/src/pwm2_16bit.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../My_MCC_Config/mcc/mcc_generated_files/system/src/clock.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../My_MCC_Config/mcc/mcc_generated_files/system/src/config_bits.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../My_MCC_Config/mcc/mcc_generated_files/system/src/interrupt.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../My_MCC_Config/mcc/mcc_generated_files/system/src/pins.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../My_MCC_Config/mcc/mcc_generated_files/system/src/system.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../My_MCC_Config/mcc/mcc_generated_files/timer/src/tmr0.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../My_MCC_Config/mcc/mcc_generated_files/uart/src/eusart1.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../My_MCC_Config/mcc/pic16f17146_pwm_lib.c")
set_source_files_properties(${I2C_to_PWM_default_default_XC8_FILE_TYPE_compile} PROPERTIES LANGUAGE C)
set(I2C_to_PWM_default_default_XC8_FILE_TYPE_link)
set(I2C_to_PWM_default_image_name "default.elf")
set(I2C_to_PWM_default_image_base_name "default")

# The output directory of the final image.
set(I2C_to_PWM_default_output_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../../out/I2C_to_PWM")

# The full path to the final image.
set(I2C_to_PWM_default_full_path_to_image ${I2C_to_PWM_default_output_dir}/${I2C_to_PWM_default_image_name})
