#!/bin/bash

# Check if the correct number of arguments are provided
if [ "$#" -ne 4 ]; then
    echo "Usage: $0 <remote_ip> <local_folder> <scp_username> <path_to_remote_dst_folder>" 
    exit 1
fi

REMOTE_IP=$1
LOCAL_FOLDER=$2
REMOTE_USER=$3 # Replace with your remote username
REMOTE_FOLDER=$4 # Replace with the remote destination folder

# Check if the local folder exists
if [ ! -d "$LOCAL_FOLDER" ]; then
    echo "Error: Local folder '$LOCAL_FOLDER' does not exist."
    exit 1
fi

# Use scp to copy all files in the local folder to the remote folder
scp -r "$LOCAL_FOLDER"/ "$REMOTE_USER@$REMOTE_IP:$REMOTE_FOLDER"

# Check if scp command was successful
if [ $? -eq 0 ]; then
    echo "Files transferred successfully to $REMOTE_IP:$REMOTE_FOLDER"
else
    echo "Error: File transfer failed."
    exit 1
fi
