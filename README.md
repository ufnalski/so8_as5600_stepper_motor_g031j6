# AS5600 stepper motor drive using low-pin-count (SO8) uC [STM32G031J6]

Me playing with a low-pin-count (SO8) uC. The goal is to build a closed-loop drive with an 8-pin microcontroller. This means that effectively 4 pins are at our disposal if we want to keep the debug interface available :slightly_smiling_face: Two pins are used to control DRV8825. The remaining two pins are for I2C - an absolute encoder and the interaction with an external system (here the source of a reference signal) have to be on that bus. This is to inspire you to experiment with I2C slaves. We usually use the I2C bus to communicate with sensors - the part on our side is to develop a code for the I2C master. Here we will develop a [potentiometer](https://github.com/ufnalski/i2c_slave_potentiometer_demo_l432kc) connected to the drive over the I2C bus. We will also develop an I2C slave compatible with an exemplary serial plotter - this is to circumvent the lack of spare pins to configure UART and create a VCP.

![STM32G031J6 low-pin-count (SO8) uC](/Assets/Images/so8_pin_layout.JPG)

# Missing files?
Don't worry. Just log in to MyST and hit Alt-K to generate /Drivers/CMCIS/ and /Drivers/STM32G0xx_HAL_Driver/ based on the .ioc file. After a couple of seconds your project will be ready for building.

# Datasheet
* [STM32G0316-DISCO Discovery kit with STM32G031J6 MCU](https://www.st.com/en/evaluation-tools/stm32g0316-disco.html) (STMicroelectronics)

> [!IMPORTANT]
> Remove LD2 to enable SDA on PA12.

> [!NOTE]
> The evaluation board is marked NRND, however the uC itself is in volume production. There is also the [STM32C011J6](https://github.com/ufnalski/so8_as5600_stepper_motor_c011j6) uC if you look for another SO8 one for your project.

# BOM
* [NEMA17 17HS4023 stepper motor](https://elektroweb.pl/pl/silniki-krokowe/1194-silnik-krokowy-nema17-17hs4023-42mm-druk-3d-cnc.html)
* [DRV8825 stepper motor controller](https://elektroweb.pl/pl/sterowniki-silnikow-krokowych/92-drv8825-sterownik-silnika-krokowego-stepstick-radiator.html)
* [AS5600 angle sensor](https://sklep.msalamon.pl/produkt/as5600-enkoder-magnetyczny-12-bit/)

![STM32G031J6 stepper motor drive in action](/Assets/Images/so8_uC_stepper_motor_drive_in_action.jpg)

# Libraries
* [AMS AS5600 Driver](https://github.com/raulgotor/ams_as5600) (Raul Gotor, raulgotor, MIT License)
* [STM32-HAL-HD44780-16x2LCD](https://github.com/Aditya-A-garwal/STM32-HAL-HD44780-16x2LCD) (Aditya-A-garwal, MIT License)

# No SWO. No VCP. I2C to its fullest!
* [CH341 USB-I2C](https://hackaday.io/project/204859-ch341-usb-i2c) (Hackaday)
* [CH341A tool](https://tomeko.net/software/CH341A_tool/) (tomeko, Tomasz Ostrowski)
* [CH341A tool [GitHub]](https://github.com/tomek-o/CH341A-tool) (tomek-o, Tomasz Ostrowski)
* [CH341 with python](https://dev.to/danielmx/ch341-with-python-52en) (Daniel Guerrero)

# No STM32G0316-DISCO available the next business day? Go for bare STM32G0316J6 uC plus e.g. STLINK-V3MINIE!
* [STLINK-V3MINIE STLINK-V3 compact in-circuit debugger and programmer for STM32](https://www.st.com/en/development-tools/stlink-v3minie.html) (STMicroelectronics)
* [STM32G031J6 Mainstream Arm Cortex-M0+ MCU with 32 Kbytes of Flash memory, 8 Kbytes RAM, 64 MHz CPU, 2x USART, timers, ADC, comm. I/F, 1.7-3.6V](https://www.st.com/en/microcontrollers-microprocessors/stm32g031j6.html) (STMicroelectronics)

![STM32G031J6 option bytes](/Assets/Images/stm32g031_option_bytes.JPG)

> [!IMPORTANT]
> Use the option bytes to resolve conflict between NRST and TIM2_CH1.

# Call to action
Create your own [home laboratory/workshop/garage](http://ufnalski.edu.pl/control_engineering_for_hobbyists/2026_dzien_otwarty_we/Dzien_Otwarty_WE_2026_Control_Engineering_for_Hobbyists.pdf)! Get inspired by [ControllersTech](https://www.youtube.com/@ControllersTech), [DroneBot Workshop](https://www.youtube.com/@Dronebotworkshop), [Andreas Spiess](https://www.youtube.com/@AndreasSpiess), [GreatScott!](https://www.youtube.com/@greatscottlab), [bitluni's lab](https://www.youtube.com/@bitluni), [ElectroBOOM](https://www.youtube.com/@ElectroBOOM), [Phil's Lab](https://www.youtube.com/@PhilsLab), [atomic14](https://www.youtube.com/@atomic14), [That Project](https://www.youtube.com/@ThatProject), [Paul McWhorter](https://www.youtube.com/@paulmcwhorter), [Max Imagination](https://www.youtube.com/@MaxImagination), [Nikodem Bartnik](https://www.youtube.com/@nikodembartnik), [Stuff Made Here](https://www.youtube.com/@StuffMadeHere), [Mario's Ideas](https://www.youtube.com/@marios_ideas), [Aaed Musa](https://www.aaedmusa.com/), [Haase Industries](https://www.youtube.com/@h1tec), [Marcin Plaza](https://www.youtube.com/MarcinPlaza), and many other professional hobbyists sharing their awesome projects and tutorials! Shout-out/kudos to all of them! Promote [README-driven learning](http://ufnalski.edu.pl/proceedings/sene2025/Ufnalski_PE_formatted_SENE_2025.pdf).

> [!WARNING]
> STM32G0 series - do try a low-pin-count uC at home and experiment with [encoders in motor drives](http://ufnalski.edu.pl/proceedings/enid2026/incremental_and_absolute_encoders.pdf) :grey_exclamation:

220+ challenges to start from: [Control Engineering for Hobbyists at the Warsaw University of Technology](http://ufnalski.edu.pl/control_engineering_for_hobbyists/Control_Engineering_for_Hobbyists_list_of_challenges.pdf).

Stay tuned!

0xBU
