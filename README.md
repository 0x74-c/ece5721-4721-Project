PROJECT : Blind Spot Radar Alert System
AUTHORS: KRISTIAN SINISHTAJ & TAJWAR CHOUDHURY

Hardware Used: 
Radar Module x2: Rd-03E 24G Human Movement : https://www.amazon.com/dp/B0D3CXT9JD?ref=ppx_yo2ov_dt_b_fed_asin_title
CAN Transceiver Module x2: TJA1051 : https://www.amazon.com/dp/B0FHKKMB36?ref=ppx_yo2ov_dt_b_fed_asin_title
LCD 240x240 Display : 3.5" SPI TFT LCD Display Module 320x480 RGB : https://www.amazon.com/dp/B0DFWL9M9B?ref=ppx_yo2ov_dt_b_fed_asin_title

References and datasheets used:
TM4C123G MCU: https://moodle.oakland.edu/pluginfile.php/11034886/mod_resource/content/0/MCU%20datasheet.pdf
320x480 RGB LCD ST7796S: https://www.displayfuture.com/Display/datasheet/controller/ST7796s.pdf
Radar Rd-03E: http://s.aithinker.com/_media/rd-03e_v1.0.0_specification.pdf

Environmental configuration: Tiva™ TM4C123GH6PM Microcontroller
TivaWare API was used to initialize and configure CAN. 
TivaWare API : https://github.com/TaLucGiaHoang/SW-TM4C.git


The objective: Mimic a Blind Spot Detection system used on automotive industry to familiarize with concepts such as CAN, UART, SSI and Radar.  

Design: The system uses a two node configuration built on the TM4C123G LaunchPad boards. The first node will read two radar sensors over UART classifying the read as clear or caution using the status byte from the radar. The status byte has three orientations; clear, moving object, or stationary object. It then sends the alert and distance over CAN through a CAN transceiver to the display node. The display node is a second TM4C123G with its own CAN transceiver which will work with a 320x480 RGB LCD using SPI to display if there is an object present as well as distance and direction of the moving object. The display will also have color indication if an object is present, green is clear and red in present.

The software is organized with two Master.c codes, one for each node. The first node initialized UART communication with the two radar sensors as well as CAN communication. It then sits in a while loop that calls the information from each of the radar sensors and creates an array for the data. Once the array is filled it is then sent over CAN to the second node. Once the second node receives the CAN frame it will check the CAN ID. If it matches it will then take the CAN frame and distribute the data to the corresponding variables based on the type of information the radar sends out. It will then 

Some key design decisions made was choosing CAN over bluetooth. CAN was chosen over bluetooth for its similarity to the automotive network. Radar sensors were also chosen over time of flight and ultrasonic sensors for distance. This was done to be more closely related to the automotive scene.






