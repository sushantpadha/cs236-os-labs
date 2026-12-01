PARTS := p2a p2b p2c p2d p2e #p2f p2g

all: $(PARTS)

%: %.c
	gcc -o $@ rwlock.c $< -lpthread

clean: 
	rm -f $(PARTS)
