# 
# Usage: To re-create this platform project launch xsct with below options.
# xsct C:\Users\Jonyxia\Desktop\project_AWR_SPI\vitis_workplace\HW_AWR_SPI\platform.tcl
# 
# OR launch xsct and run below command.
# source C:\Users\Jonyxia\Desktop\project_AWR_SPI\vitis_workplace\HW_AWR_SPI\platform.tcl
# 
# To create the platform in a different location, modify the -out option of "platform create" command.
# -out option specifies the output directory of the platform project.

platform create -name {HW_AWR_SPI}\
-hw {C:\Users\Jonyxia\Desktop\project_AWR_SPI\design_A2.xsa}\
-proc {ps7_cortexa9_0} -os {standalone} -out {C:/Users/Jonyxia/Desktop/project_AWR_SPI/vitis_workplace}

platform write
platform generate -domains 
platform active {HW_AWR_SPI}
bsp reload
domain active {zynq_fsbl}
bsp reload
domain active {standalone_domain}
bsp setlib -name libmetal -ver 2.6
bsp setlib -name xiltimer -ver 1.3
bsp setlib -name xilflash -ver 4.10
bsp write
bsp reload
catch {bsp regenerate}
platform generate
platform generate
platform generate
platform generate
