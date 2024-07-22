import sys
import os 
import subprocess

# Define the dictionary to store benchmark names and their parameters


if(len(sys.argv) != 5 ):
    print("Use: <path_to_exe_folder> <path_to_src_folder> <output_file_folder> <num_runs>")
    exit()
exe_folder=sys.argv[1]
src_folder=sys.argv[2]
out_folder=sys.argv[3]
num_runs=sys.argv[4]

# TODO: set path for input and output file
benchmarks = {
    "axpy": "8192",
    "blackscholes": f'1 {src_folder}/blackscholes/input/in_16K.input prices.txt',
    "jacobi-2d": "256 100 output.txt",
    "pathfinder": "2048 256 output.txt",
    "particlefilter": "-x 128 -y 128 -z 16 -np 4096",
    "streamcluster": "10 20 128 8192 8192 1000 none output.txt 1",
    "tsvc-old": "",
    "nw": "2048 10 2"  
}


for file in os.listdir(exe_folder):
    file_path=f'{exe_folder}{file}'
    print(f'********** Executing benchmark {file} **********\n')
    for run in range(0,int(num_runs)):
        # file containing the output of each single run
        log_file = f'{out_folder}/{file}/{file}_run{run}.log'
        
        os.makedirs(os.path.dirname(log_file), exist_ok=True)
        
        # each application has differnt input paramters separated by a space 
        exe_args_split = benchmarks[file].split(" ")
        # build the command to execute with all cmd line parameters
        command=[file_path]

        for arg in exe_args_split:
            print(arg)
            command.append(arg)
        if  "" == benchmarks[file] :
            command=[file_path]    
        print(command)
        # save the output in the log file
        with open(log_file, 'a+') as log:
            # execute program
            result = subprocess.run(command, stdout=log)
            print(result)
