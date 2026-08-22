#  Useful Resources 
## Websites 
- C Library Functions:  https://www.ibm.com/docs/en/i/7.6.0?topic=extensions-standard-c-library-functions-table-by-name
- GNU Linux Commands: https://ftp.gnu.org/old-gnu/Manuals/glibc-2.2.3/html_chapter/libc_toc.html#TOC14

## Useful Linux Commands For Docker Container
### How To Enter Docker Container
1.  First, cd into IVC/CS36 directory
2.  Compile code or adjustments  
-   Inside Docker Container 
        ```objc
        gcc -o <filename executeable> <filename.c> -> gcc -o HelloWorld HelloWorld.c
        gcc:latest gcc -o HelloWorld HelloWorld.c
        ```
-   Outside Terminal 
        ```objc 
        docker run --rm -it -v "/Users/stanleyhuang/IVC/CS36/Assignments/Week1":/myapp -w /myappz
        ```
3.  Run docker terminal for x-code app: 
        ```objc
        docker run --rm -it -v "/Users/stanleyhuang/IVC/CS36/Assignments/Week1":/myapp -w /myapp gcc:latest bash
        ```
### FAQ
- --rm -> combines 3 docker commands: docker run, docker start, and docker rm; docker rm automatically deletes container to free up disk space.
- -i -> interactive docker container, which enables us to write commands. 
- -t -> psuedo text web terminal which enables physical prompts, colored text, and tab completion
- gcc:latest -> GNU linux compiler which enables us to compile files: Objective-C, C++, Fortran, ADA, and GO.
- bash -> (bourne again shell) which takes commands & passes it to system kernel and then returns the output by printing results.

