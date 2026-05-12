PROTO_SRC = ../protocol/service.proto
PROTO_OUT = proto
GOOGLEAPIS = ../vendor/googleapis

.PHONY: proto-gen-go build run

proto-gen-go:
	mkdir -p $(PROTO_OUT)
	protoc \
		-I ../protocol \
		-I $(GOOGLEAPIS) \
		--go_out=$(PROTO_OUT) \
		--go_opt=paths=source_relative \
		--go-grpc_out=$(PROTO_OUT) \
		--go-grpc_opt=paths=source_relative \
		--grpc-gateway_out=$(PROTO_OUT) \
		--grpc-gateway_opt=paths=source_relative \
		service.proto
	@if [ -f $(PROTO_OUT)/service_grpc.pb.go ]; then mv $(PROTO_OUT)/service_grpc.pb.go $(PROTO_OUT)/service.grpc.pb.go; fi

build: proto-gen-go
	go build -o gateway .

run:
	MAGNETIC_GRPC_ADDR=127.0.0.1:50051 GATEWAY_HTTP_PORT=8080 go run .
