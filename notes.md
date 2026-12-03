First Problem runnign into right now is that CHIP-8 Instructions are 16 bits long. 
UPDATE: Honestly wasn't bad reminded me of intro to Computing class going over instructions. Literally all I had to do was shift the Memory of the first memory address over 8 bits to the right and then or it with the second half.

Something to take note of is that when uint8_t characters are printed out to cout they come out as ASCII characters so if you want them to actually print out as nubmers then cast them to int: static_cast<int>()

In c++ int promotion happens before any operations by the way. For example: if we are adding uint8_t integers then first it will be promoted to a 32 bit int and then the operations will happen. After that then the 24 leading bits are just cut off. 

for file io #include <fstresm>