FROM golang:1.24-alpine AS builder
WORKDIR /src
COPY go.mod go.sum ./
RUN go mod download
COPY . .
RUN CGO_ENABLED=0 go build -o /out/stillat-cloud ./cmd/stillat-cloud

FROM alpine:3.21
RUN apk add --no-cache ca-certificates
COPY --from=builder /out/stillat-cloud /usr/local/bin/stillat-cloud
EXPOSE 8080
ENTRYPOINT ["/usr/local/bin/stillat-cloud"]
