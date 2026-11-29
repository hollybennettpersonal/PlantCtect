# Sprayer Mods - YOSO (You Only Spray Once)

### Dependencies
- [OpenCV](https://docs.opencv.org/4.x/d7/d9f/tutorial_linux_install.html) (from source, for C/C++)
- [CUDA Toolkit](https://developer.nvidia.com/cuda-toolkit)
- [TensorRT](https://developer.nvidia.com/tensorrt#:~:text=NVIDIA%20%C2%AE%20TensorRT%E2%84%A2%20is,for%20deep%20learning%20inference%20applications.) version 7.2.3.4
- [CUDNN](https://developer.nvidia.com/cudnn)
- [Serial](https://github.com/wjwwood/serial.git) -> Instructions in [documentation.txt](documentation.txt)
- [NLohmann](https://github.com/nlohmann/json.git) -> Instructions in [documentation.txt](documentation.txt)
  
### To Build...
0. Follow the instructions to install dependencies in [documentation.txt](documentation.txt)  
1. Clone this repository
2. Right click on CMakeLists.txt, and select ```Configure All Projects```
3. Again, right click on CMakeLists.txt and select ```Build All Projects```
4. In the base directory of the repo, run ```make``` command.  
  
### To Run...
```./Inference```  
  
**Flags**  
*All flags are optional*  
**-d**: displays frame  
**-f**: turns on fallow detection  
**-s**: saves input, display, and mask output  
**-t**: turns on testing (does not send spray signals to solenoids)  
  
### Configuration 
Our code allows users to configure various parameters without needing to re-build.  
In order to do so:
- Edit the file, ```config_atv.json``` or ```config_test.json``` if you're running production or testing, respectively.
- For instructions, refer to ```documentation/config_instructions.txt```
- **Note**, if you're using precision=0 (Int8) quantization, also read ```documentation/Int8_instructions.txt```

### To Run on System Startup...
```For Ubuntu 18.04: add the following to Startup Applications. Replace path with path to your repository```  
**name**: Startup Script  
**command**: gnome-terminal -x bash -c "cd /home/sprayer/Documents/PlantCtect/; sh run_startup.sh; exec bash" -- 

### Our Programming Strategy:  
1. For a PS, create a new branch from master
2. Commit only to that branch until the code is **FULLY TESTED**
3. Then, create a pull request into **development**
4. Get someone else to review that pull request
5. Merge into **development**
6. Test in **development**
7. Once verified, make a PR to merge **development** into **master**  
  a. **DO NOT DELETE development BRANCH**
