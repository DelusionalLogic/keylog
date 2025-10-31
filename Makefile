libkeylog.so : keylog.o
	$(CC) $^ $(CFLAGS) -shared -o $@ -fPIC -ldl $(LDFLAGS)

clean:
	$(RM) keylog.o libkeylog.so
