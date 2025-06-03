




all: sende eipcd

sende: sende.o
	cc -o sende -g sende.o
sende.o: sende.c daemon.h
	cc -c -g sende.c

eipcd: eipcd.o
	cc -o eipcd -g eipcd.o
eipcd.o: eipcd.c daemon.h
	cc -c -g eipcd.c

clean:
	rm -f *.o core sende eipcd *.BAK *.CKP
