#  Useful Resources 
## Websites 
- C Library Functions:  https://www.ibm.com/docs/en/i/7.6.0?topic=extensions-standard-c-library-functions-table-by-name
- GNU Linux Commands: https://ftp.gnu.org/old-gnu/Manuals/glibc-2.2.3/html_chapter/libc_toc.html#TOC14

## Useful Linux Commands For Docker Container
### How To Enter Docker Container
-   ```cd IVC/CS36```
-   Compile: Inside Docker Container 
        ```objc
        gcc:latest gcc -o <filename executeable> <filename.c>
        ```
-   Outside Terminal: Getting Into Docker Container 
        ```objc 
        docker run --rm -it -v "/Users/stanleyhuang/IVC/CS36/Assignments/Week1":/myapp -w /myappz gcc:latest bash
        ```
-   Docker Container & Compile Code: 
        ```objc
        docker run --rm -it -v "/Users/stanleyhuang/IVC/CS36/Assignments/Week1":/myapp -w /myapp gcc:latest gcc -o <filename executeable> <filename.c>
-   Running Code: 
        ```objc 
        ./<exectueable>
        ```
### FAQ
- --rm -> combines 3 docker commands: docker run, docker start, and docker rm; docker rm automatically deletes container to free up disk space.
- -i -> interactive docker container, which enables us to write commands. 
- -t -> psuedo text web terminal which enables physical prompts, colored text, and tab completion
- gcc:latest -> GNU linux compiler which enables us to compile files: Objective-C, C++, Fortran, ADA, and GO.
- bash -> (bourne again shell) which takes commands & passes it to system kernel and then returns the output by printing results.

