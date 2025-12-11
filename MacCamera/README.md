Objective: 

This program accepts a video file and dumps the frame into OBS Virtual Camera. 

Installation:

Only once on the machine:
1.Install the OBS software(Version >= 1.26.2) 
2.Set up the properties of Virtual Camera ( Size and FPS)   
o

mkdir build
cd build
ccmake ../

It will create an executable "vircam" in the build directory.

Execution:
vicam  filename.mp4   (any video file which is acceptable by OpenCV)

Nothing will appear on the screen as the frame will be streamed to the
"OBS Virtual Camera".


Now use any application that accepts virtual camera. The movie will
start playing.






