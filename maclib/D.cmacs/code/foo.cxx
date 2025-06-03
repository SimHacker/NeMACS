
//  a different sort of comment -- C++ Comment
//  Note for below: bubble-{end,begin}-char is "|"
/* some comments are multiline -- C++ Comment
 * 
 */
#include <stream.h>

class mine {
    long f;
    long x;
}

class <identifier> {

    |public: <identifier>|
}

main (int argc, char * argv)
{
    mine            input;
    mine            output;

    if (<condition>) <statement>
    |else <statement>|
    for (<start>; <while>; <increment>;) <statement>
    while (<condition>) <statement>
    do <statement> while (<condition>);
    switch (<expression>) {
	case <constant>: |<statement>|
	case <constant>: |<statement>|
	default: |<statement>|
    }
}
