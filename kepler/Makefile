PROTO_SRC = ../magnetic/protocol/service.proto
GENERATED = Kepler/Generated

.PHONY: proto-gen
proto-gen:
	protoc \
		--swift_out=$(GENERATED) \
		--grpc-swift_out=$(GENERATED) \
		--proto_path=../magnetic/protocol \
		$(PROTO_SRC)
	@echo "Proto stubs regenerated in $(GENERATED)/"
