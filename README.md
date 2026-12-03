Alfar is a chord sythn for the arduino

Function calls take a lot of time with respect to a 25is ISR, but they do keep things neat, In this branch we attempt to clean up our code by putting input reads into a function call. We also want to move the lookout tables into a header file.

4 note codes make the ISR take longer by an amount of 2us