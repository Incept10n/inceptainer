# How to Launch

```
gcc -Wall -Wextra main.c -lyaml -o inceptainer
```
After build launch binary with `sudo` because some namespace creation needs `sudo` to be created.

# Misc

## Namespaces
i can isolate proccesses in:
- mnt 
- pid
- network
- utc
- usr
- cgroup
- ipc

## What program do:




## Thoughts:
Firstly i need to parse yaml with user command i want to isolate in new namespaces. Let it be three fields:

container_name:
    command: ""
    cpu: ""
    ram: ""
    disk: ""

also i want to inspect the proccess so i want to intersept some stdout by the main programm and save it somewwhere on the system

I have emplemented changeing basic UTC namespace. 
