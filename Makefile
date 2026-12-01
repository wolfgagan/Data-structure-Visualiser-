.PHONY: all backend test dev build start clean

all: backend

backend:
	$(MAKE) -C backend all

test:
	$(MAKE) -C backend test
	npx --yes tsx --test src/utils/dsaLayout.test.ts

dev: backend
	npm run dev

build: backend
	npm run build

start: backend
	NODE_ENV=production npm start

clean:
	$(MAKE) -C backend clean
	npm run clean
