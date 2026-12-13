# MiniC playground

A local web front end for MiniCCompiler. It uses the existing Windows compiler and shows the output from each phase beside the source code.

## Run it

Use Windows PowerShell with Node.js 18 or later and MinGW g++ on your PATH. From the MiniCCompiler project folder, build the compiler if you do not already have compiler.exe, then start the playground.

~~~powershell
.\build.ps1
node .\UI\server.js
~~~

Open [the local playground](http://127.0.0.1:8080). The arithmetic example runs when you open the page. You can also edit the source, open an .mc file, or choose another example. Click **Compile & run** or press **Ctrl+Enter** to run it. The **Optimized** tab shows the original and simplified instructions. For a source error, **Go to error** moves the editor to the reported position.

If port 8080 is in use, run node .\UI\server.js 8081 and open http://127.0.0.1:8081. Press **Ctrl+C** in PowerShell to stop the server.

## Files

- **server.js** serves the page and receives compilation requests.
- **compiler.js** runs compiler.exe and separates the phase details, program output, and diagnostics.
- **public/** contains the editor, phase views, and styles.

The server listens on 127.0.0.1. It runs one program at a time with a 15-second limit and keeps generated files in a temporary folder for that run. There are no npm packages to install.
