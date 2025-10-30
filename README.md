Takeout the directory from Homework1_group the directory and put them in ~/ros2_ws/src


**For GAZEBO TREE**
```
export GZ_SIM_RESOURCE_PATH=~/ros2_ws/src/
```

**For GAZEBO CLASSIC**
```
export GAZEBO_RESOURCE_PATH=~/ros2_ws/src/
```

***

To select the controller from the launcher (position or trajectory):
```
ros2 launch armando_gazebo armando_world.launch.py control_mode:=position
```
default is position


Then we can run ros2 in another console and select the controller (position or trajectory)
```
ros2 run armando_controller arm_controller_node --ros-args -p control_mode:=position
```
default is position

For Trajectory control the command is 
```
ros2 run armando_controller arm_controller_node --ros-args -p control_mode:=trajectory -p velocities:='[0.1, 0.2, 0.2, 0.2]'
```
the default velocities vector is [0.0,0.0,0.0,0.0]. Remember to always indicate the vector value in the form integer.decimal, even if the decimal part is 0
