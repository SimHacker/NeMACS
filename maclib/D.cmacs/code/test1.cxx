//
// test1.cxx -- demo a class of set of ints
// takes 2 arguments.
// test1 n m  -- n number of elements in set of size m
//	      -- randomly fills it in in order
// Straight from Stroustrup's book.
//
// 

/*
 * "star" comments are sensed as a seperate major mode.  
 */
class intset {
    int cursize, maxsize;
    int *x;
public: 
    intset(int m, int n);	// at most m ints in 1..n
    ~intset();

    int member(int t);		// is "t" a member?
    void insert(int t);		// add "t" to set

    void iterate(int& i)	{ i = 0; }
    int  ok(int& i)		{ return i<cursize; }
    int  next(int& i)		{ return x[i++]; }
};

// extern int atoi(char*);
// -- already done in stream.hxx

extern int rand();		// not too random: beware

int randint(int u)		// in the range 1..u
{
    int r = rand();
    if (r < 0) r = -r;
    return 1 + r%u;
}

intset::intset(int m, int n)	// at most m ints in 1..n
{
    void error(char *);
    if (m < 1 || n<m) error("illegal intset size");
    cursize = 0;
    maxsize = m;
    x = new int[maxsize];
}

intset::~intset()
{
    delete x;
}

void intset::insert(int t)
{
    void error(char *);
    if (++cursize > maxsize) error("too many elements");
    int i = cursize - 1;
    x[i] = t;

    while (i>0 && x[i-1] > x[i]) {
	int t = x[i];	    // swap x[i] and [i-1]
	x[i] = x[i-1];
	x[i-1] = t;
	i--;
    }
}

int intset::member(int t)	// simple binary search
{
    int l = 0;
    int u = cursize-1;

    while (l <= u) {
	int m = (l+u)/2;
	if (t < x[m]) 
	    u = m - 1;
	else if (t > x[m]) 
	    l = m + 1;
	else 
	    return 1;	    // found
    }
    return 0;		    // not found
}
    
#include <stream.hxx>

void print_in_order(intset * set)
{
    int var;
    set->iterate(var);
    while (set->ok(var)) cout << set->next(var) << "\n";
}

void error (char *s)
{
    cerr << "set: " << s << "\n";
    exit(1);
}

main (int argc, char *argv[])
{
    if (argc != 3)
	error("two arguments expected");
    int             count = 0;
    int             m = atoi(argv[1]);     //number of set members
    int             n = atoi(argv[2]);     //in the range 1..n
    intset	    s (m, n);

    cout << "Random set of ints: " << m << " members in a set ";
    cout << "of size " << n << "\n";

    while (count < m) {
	int             t = randint(n);
	if (s.member(t) == 0) {
	    s.insert(t);
	    count++;
	}
    }

    print_in_order (&s);
}
