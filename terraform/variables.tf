variable "aws_region" {
  description = "الـ AWS region اللي هننشئ فيه الموارد"
  type        = string
  default     = "eu-north-1"
}

variable "instance_type" {
  description = "نوع سيرفر الـ EC2 (t3.micro داخل الـ Free Tier)"
  type        = string
  default     = "t3.micro"
}

variable "key_name" {
  description = "اسم الـ Key Pair بتاعك في AWS (لازم يكون موجود بالفعل في حسابك)"
  type        = string
}

variable "s3_bucket_name" {
  description = "اسم الـ S3 bucket (لازم يكون فريد عالميًا على مستوى AWS كله)"
  type        = string
}

variable "allowed_ssh_cidr" {
  description = "Who may SSH to the server. Use your own IP, e.g. 41.35.10.20/32 (default: anyone)"
  type        = string
  default     = "0.0.0.0/0"
}
