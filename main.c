#include <unistd.h> //frame rate
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/pixdesc.h>
#include <stdio.h>

int rez = 8; 
char* grey10 = "@%#*+=-:. ";
//char* grey70 = "$@B%8&WM#*oahkbdpqwmZO0QLCJUYXzcvunxrjft/\|()1{}[]?-_+~<>i!lI;:,\"^‘’. ";

void render(char* newFrame){
    printf("\033[H");
    printf("%s", newFrame); //its a 1d array in memory one must imagine
    fflush(stdout);
}

void calc(AVFrame* frame) {
    int height = frame->height, width = frame->width;
    int nH = height / rez, nW = width / rez;  
    int L, y;  
    char newFrame[nH][nW + 1]; 
    //frame generation
    for (int i = 0; i < nH * nW; i++) {
        L = 0; 

        // Calculate block position (row and column in ASCII grid)
        int cH = i / nW;  // Index / row (size my silly ahh did not undertand this)
        int cW = i % nW;  
        int start_x = cW * rez;  // value of frame that correlates to vid
        int start_y = cH * rez;  

        // Loop through the pixels in the block
        for (int h = start_y; h < start_y + rez; h++) {
            for (int x = start_x; x < start_x + rez; x++) {
                // Edge check 
                if (x < width && h < height) {  
                    // Grabs luminocity at data[0](YSV) Then indexes using 'height' and distance
                    y = frame->data[0][h * frame->linesize[0] + x];  
                    L += y;  
                }
            }
        }

        L /= (rez * rez);

        //  binary ascii 
        //char gen = (L > 190) ? '@' : '.';  

        //Grey10 implementation 
        char gen = grey10[L/26];

        //Grey70 implementation ******DOESNT WORK*****
        // double x = 0.27;
        // int g = L * x;
        // char gen = grey70[g];

        newFrame[cH][cW] = gen;  
    }

  

    // image print
    for (int h = 0; h < nH; h++) {
        newFrame[h][nW] = '\n';  
    }
    render(newFrame);
}

int main(int argc, char** argv) {
    FILE *debug = freopen("debug.txt", "w", stderr);
    if (debug == NULL) {
        fprintf(stderr, "Error opening debug file\n");
        return 1;
    }
    setbuf(stderr, NULL);  // Disables buffering (unbuffered)

    char* video = "video.mp4";
    if (argc > 1){
        video = argv[1];
    }
    fprintf(stderr, "argc = %d, argv = %s \n", argc, *argv);

    AVFormatContext *format_ctx = NULL;

    // Open the video file
    if (avformat_open_input(&format_ctx, video, NULL, NULL) != 0) {
        printf("Error opening video file: %s\n", video);
        printf("default is video.mp4\n");
        return 1;  // Exit if file can't be opened
    }

    // Retrieve stream information
    if (avformat_find_stream_info(format_ctx, NULL) < 0) {
        printf("Error retrieving stream information\n");
        avformat_close_input(&format_ctx);
        return 1;
    }

    // Find the video stream
    int video_stream_index = av_find_best_stream(format_ctx, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
    if (video_stream_index < 0) {
        printf("Error finding video stream\n");
        avformat_close_input(&format_ctx);
        return 1;
    }

    // Retrieve the video stream
    AVStream *video_stream = format_ctx->streams[video_stream_index];

    // Find the codec for the video stream
    AVCodec *codec = avcodec_find_decoder(video_stream->codecpar->codec_id);
    if (!codec) {
        printf("Error finding codec for video stream\n");
        avformat_close_input(&format_ctx);
        return 1;
    }

    // Allocate codec context
    AVCodecContext *avctx = avcodec_alloc_context3(codec);
    if (!avctx) {
        printf("Error allocating codec context\n");
        avformat_close_input(&format_ctx);
        return 1;
    }

    // Copy codec parameters to codec context
    if (avcodec_parameters_to_context(avctx, video_stream->codecpar) < 0) {
        printf("Error copying codec parameters\n");
        avcodec_free_context(&avctx);
        avformat_close_input(&format_ctx);
        return 1;
    }
    
    //debug
    fprintf(stderr, "Pixel Format: %s\n", av_get_pix_fmt_name(avctx->pix_fmt));


    // Open the codec
    if (avcodec_open2(avctx, codec, NULL) < 0) {
        printf("Error opening codec\n");
        avcodec_free_context(&avctx);
        avformat_close_input(&format_ctx);
        return 1;
    } 

    AVPacket packet;
    AVFrame *frame = av_frame_alloc();
    
    // Main decoding loop
    while (av_read_frame(format_ctx, &packet) >= 0) {
        if (packet.stream_index == video_stream_index) {
            // Send the packet to the decoder
            int ret = avcodec_send_packet(avctx, &packet);
            if (ret < 0) {
                printf("Error sending packet to decoder: %s\n", av_err2str(ret));
                av_packet_unref(&packet);
                continue;
            }

            // Process frames
            while (avcodec_receive_frame(avctx, frame) >= 0) {
                calc(frame);
                // "Frame Rate"
                usleep(33000);  
            }

            av_packet_unref(&packet);  //mem mangemant 
        }
    }

    printf("\033[H\033[J");
    av_frame_free(&frame);
    avcodec_free_context(&avctx);
    avformat_close_input(&format_ctx);
    fclose(debug);
    return 0;
}
