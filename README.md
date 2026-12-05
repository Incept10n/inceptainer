# How to Launch

```
make
```

To clean:
```
make clean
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
    base-layer: busybox (i will support only it for now for basic command use)
    command: ""
    cpu: ""
    ram: ""
    disk: ""

also i want to inspect the proccess so i want to intersept some stdout by the main programm and save it somewwhere on the system

I have emplemented changing basic UTC namespace. 
