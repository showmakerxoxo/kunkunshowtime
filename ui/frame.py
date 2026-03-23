import cv2
import os

# 创建保存帧的目录
if not os.path.exists('frames'):
    os.makedirs('frames')

# 读取视频文件
video = cv2.VideoCapture('cxkShowtime.mp4')

# 初始化帧计数器
count = 0
frame_interval = 10  # 每隔10帧保存一次
frame_counter = 0  # 用于计数间隔

while True:
    success, frame = video.read()
    if not success:
        break

    frame_counter += 1  # 每次读取一帧，计数器加1

     # 如果达到间隔并且未超过最大帧数限制
    if frame_counter >= frame_interval:
        # 将帧缩放到113x64
        resized_frame = cv2.resize(frame, (113, 64), interpolation=cv2.INTER_AREA)

        # 保存缩放后的帧为图片
        cv2.imwrite(f'frames/frame_{count:04d}.png', resized_frame)
        count += 1
        frame_counter = 0  # 重置间隔计数器

video.release()
print(f'Total {count} frames extracted.')
