
class istream {
    // ...
    public: 
	istream& operator>>(char *);	// strings
	istream& operator>>(char&);	// character
	istream& operator>>(short&);
	istream& operator>>(int&);
}

istream& istream::operator>>(char& c)
{
	// skip whitespace
    int a;
	// somehow read a character into "a"
    c = a;
}

istream& operator>>(istream& s, complex& a)
/*
 * input formats for a complex; "f" indicates a float:
 *	f
 *	( f )
 *	( f, f )
 */
{
    double re = 0, im = 0;
    char   c = 0;

    s >> c;
    if (c == '(') {
	s >> re >> c;
	if (c == ',') s >> im >> c;
	if (c != ')') s.clear(_bad);	// set the state
    }
    else {
	s.putback(c);
	s >> re;
    }

    if (s) a = complex(re,im);
    return s;
}
