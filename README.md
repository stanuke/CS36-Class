# CS36 coursework

## AI credits

Claude, ChatGPT, Gemini, and I collaborated on the code for [Arena Battle](Assignments/Case-Study/).

<!-- Avatars from https://github.com/lobehub/lobe-icons (see .github/credits/LICENSE). -->
<p>
  <img src=".github/credits/claude.webp" alt="" width="28" height="28" align="middle"> <strong>Claude</strong> &nbsp;&nbsp;
  <img src=".github/credits/openai.webp" alt="" width="28" height="28" align="middle"> <strong>ChatGPT</strong> &nbsp;&nbsp;
  <img src=".github/credits/gemini.webp" alt="" width="28" height="28" align="middle"> <strong>Gemini</strong>
</p>

## Useful Resources

### Websites
- C Library Functions:  https://www.ibm.com/docs/en/i/7.6.0?topic=extensions-standard-c-library-functions-table-by-name
- GNU Linux Commands: https://ftp.gnu.org/old-gnu/Manuals/glibc-2.2.3/html_chapter/libc_toc.html#TOC14

### Useful Linux Commands For Docker Container
#### How To Enter Docker Container
-   ```cd IVC/CS36```
-   Start a Docker container for a specific assignment week:
        ```
        docker run --rm -it -v "/Users/stanleyhuang/IVC/CS36/Assignments/Week2":/myapp -w /myapp gcc:latest bash
        ```
-   Compile inside the Docker container:
        ```
        gcc <filename.c> -o <executable>
        ```
        Example:
        ```
        gcc lab02-if-statements.c -o lab02-if-statements
        ```
-   Outside Terminal: Getting Into Docker Container 
        ``` 
        docker run --rm -it -v "/Users/stanleyhuang/IVC/CS36/Assignments/<insert week #>":/myapp -w /myapp gcc:latest bash
        
        docker run --rm -it -v "/Users/stanleyhuang/IVC/CS36/Assignments/Week2":/myapp -w /myapp gcc:latest bash
        ```
-   Docker Container & Compile Code: 
        ```
        // don't forget to change week #'s
        docker run --rm -it -v "/Users/stanleyhuang/IVC/CS36/Assignments/Week2":/myapp -w /myapp gcc:latest gcc lab02-if-statements.c -o lab02-if-statements
        ```
-   Running Code: 
        ```
        ./<executable>
        ```
#### FAQ
- --rm -> combines 3 docker commands: docker run, docker start, and docker rm; docker rm automatically deletes container to free up disk space.
- -i -> interactive docker container, which enables us to write commands. 
- -t -> psuedo text web terminal which enables physical prompts, colored text, and tab completion
- gcc:latest -> GNU linux compiler which enables us to compile files: Objective-C, C++, Fortran, ADA, and GO.
- bash -> (bourne again shell) which takes commands & passes it to system kernel and then returns the output by printing results.
