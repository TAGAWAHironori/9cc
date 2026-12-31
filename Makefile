CFLAGS=-std=c11 -g -static

9cc: 9cc.c
# インデントはタブで行うこと！
test:9cc
		./test.sh

clean:
		rm -f 9cc *.o *~ tmp*

# Macからはこちらを使う（x86-64のLinuxコンテナの中でmake testを実行する）
docker-build:
	docker build --platform linux/amd64 -t 9cc-x86 - < Dockerfile

docker-test:
	docker run --rm --platform linux/amd64 -v "$(CURDIR)":/9cc 9cc-x86 make test

.PHONY: test clean docker-build docker-test
