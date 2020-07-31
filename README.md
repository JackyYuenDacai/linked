# linked

A Programming Language called Linked designed for LinkedProcess

## What it needs :
* Compile to bytecode
* Easy to use entry library which allows user to feed bytecode and execute.
* Support multiple data type
* Allow definition of commonly used data fields.
* Allow predefined concurrent code blocks.

## Data type
### Fundamental data type
* int
* byte
* float
* bool

### Complex data type
* string
* matrix
* struct

all announcements of fields is treated as defined at the beginning of code block.
all announcements of fields and function without parents is treated as defined as global.

## Reserved keyword:
* shared
* int
* byte
* float
* string
* matrix
* func
* while
* for
* if
* else
* extern
* concurrent
* true
* false

## Operators
* (+ - * /)
* %
* ^
* !
* .
* []
* =
* ++
* --
* &&
* ||
* ()

## Fundamental operations
* Define functions / structures
* Get return data
* Pass Parameters
* Call functions
* Arithmetic
* Assign
* Addressing
* Comparing
* Boolean rundown

## Example syntax
```c++
struct yuv{
    matrix b;
}
extern printHelloWorld();
yuv r = [0,0,0,0];
matrix a = [0,0,0,0];
a[0] = 0xD;
a[1] = 0xC;
matrix b = [1,1,1,1];
b[2] = 0xE;
int c = dot(a,b);
int d = hello();
func hello(){
    return 0xF;
}
for(int i=0;i<3;i++){
    a[0]++;
}
while(d<0){
    a[1]++;
}
```