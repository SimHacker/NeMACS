
#include <stream.h>

class foo {
    char *string;
    int   inited;
    public: 
    foo foo(int x=256)	    {if (!inited) string = malloc(x);}
    foo ~foo()		    {if (inited) free(string);}
    operator== (foo x,foo y) {return (!strcmp(x.string,y.string));}
    operator< (foo x,foo y)  {return (strcmp(x.string,y.string)<0);}
    operator> (foo x,foo y)  {return (strcmp(x.string,y.string)>0);}
    operator= (foo x, foo y) {return strcpy(x.string,y.string);}
    operator<<(foo x, istream&) {return ( fscanf(istream.file, "%s",string));}
    operator>>(foo x, ostream&) {return ( fprintf(ostream.file,"%s",string));}
}


main (int argc, char *argv[]){
    foo one;
    foo two;

    cout << " Type in a string please:";
    cin >> one;
    cout << " Type in another:";
    cin >> two;
    cout << "they are: " << one << " and " << two;
}
