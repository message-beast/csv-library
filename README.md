## CSV PARSER (ROW FOCUSED)

### SUPPORTED FORMATS
1. **Standard CSV**
2. **Non-Standard CSV**


this parser is row focused. it is not designed to teach ml or to use avx extensions on trainging dataset. the main guarantee of this parser is to be flexible on row. and it is usefull when you want controll and data flow to the row, rather than the column, this can be used for scanning sequential row values to get something.

in short, this parser is very powerfull and fast and also memory optimized and also has no memory leaks.

### sample csv parsing
<img src="images/sc.png" width="90%" height="auto" >


### sample speed test

<img src="images/sc2.png" width="70%" height="auto" >


### Requirements
1. Linux kernel
2. gcc and gas assembler
