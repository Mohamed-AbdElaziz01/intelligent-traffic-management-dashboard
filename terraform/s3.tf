resource "aws_s3_bucket" "traffic_backups" {
  bucket = var.s3_bucket_name

  tags = {
    Name = "traffic-project-backups"
  }
}

resource "aws_s3_bucket_versioning" "traffic_backups_versioning" {
  bucket = aws_s3_bucket.traffic_backups.id
  versioning_configuration {
    status = "Enabled"
  }
}
