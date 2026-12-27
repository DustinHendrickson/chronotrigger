/*
 * movie_draw.c: the movie in the window, as large as it fits there.
 *
 * The disc's frames are 4:3, with black rows above and below the picture, which is about as wide as 16:9. The black
 * rows are not drawn: a wide window has the picture at its full width.
 *
 * It is painted pictures of few dots, shown at six times their size and more. So what the packing left in a frame is
 * taken out (movie_smooth.c), and the GPU makes it larger along its edges (shaders/movie.shade): three times first, and
 * from there as large as the window, a little sharper, since what is enlarged looks softer than it was.
 */
#include "movie/movie.h"
#include "nshvc/nshvc.h"

enum { FIRST_TIMES = 3, BETWEEN_WIDTH = FIRST_TIMES * MOVIE_WIDTH, BETWEEN_HEIGHT = FIRST_TIMES * PICTURE_HEIGHT };
/* What shaders/movie.shade is told: how much sharper than it was. */
enum { SHARPER };
static const float sharper = 0.8f;

void movie_follow(void)
{
    if (!movie_shows()) {
        movie_sound_off();
        return;
    }
    movie_stream_to(movie_shown.movie, movie_shown.at);
    movie_sound_at(movie_shown.at, movie_shown.faded != 0);
}

/* The frame that is due, as an image of its own size. Before the first, and where the file has none, it is what was
   there before. */
static nshvc_image image_now(void)
{
    static u32 frame[MOVIE_WIDTH * MOVIE_HEIGHT], shown[MOVIE_WIDTH * PICTURE_HEIGHT];
    static nshvc_image image;
    static u8 sent_movie;               /* what the image has */
    static u32 sent_number;
    u32 number = movie_frame_due(), size;
    const u8 *data;

    if (image.id == 0) {
        image = nshvc_image_create(MOVIE_WIDTH, PICTURE_HEIGHT, NSHVC_IMAGE_RGBA);
    }
    movie_stream_to(movie_shown.movie, movie_shown.at);
    if (movie_shown.movie != sent_movie || number < sent_number) {
        static const u32 black[MOVIE_WIDTH * PICTURE_HEIGHT];

        nshvc_image_write(image, black);
        sent_movie = movie_shown.movie;
        sent_number = 0;
    }
    data = number == sent_number ? NULL : movie_stream_frame(number, &size);
    if (data != NULL) {
        movie_frame_unpack(data, size, frame);
        movie_smooth(frame + PICTURE_TOP * MOVIE_WIDTH, movie_frame_coarse(data, size), shown);
        nshvc_image_write(image, shown);
        sent_number = number;
    }
    return image;
}

/* The picture made three times as large, along its edges. */
static nshvc_image between_of(nshvc_image image, const nshvc_material *along_edges)
{
    static const nshvc_rect all = { 0.0f, 0.0f, BETWEEN_WIDTH, BETWEEN_HEIGHT };
    static nshvc_draw_list list;
    static nshvc_image between;

    if (list.id == 0) {
        list = nshvc_draw_list_create();
        nshvc_draw_samples(list, 1);
        between = nshvc_image_create(BETWEEN_WIDTH, BETWEEN_HEIGHT, NSHVC_IMAGE_RGBA);
    }
    nshvc_draw_list_clear(list, BETWEEN_WIDTH, BETWEEN_HEIGHT);
    nshvc_draw_image(list, image, &all, along_edges);
    nshvc_draw_list_to_image(list, between);
    return between;
}

/* Without a window the picture has the movie's own size. */
void movie_draw(void)
{
    static nshvc_draw_list list;
    static nshvc_material along_edges, along_edges_sharper;
    nshvc_display window = nshvc_display_info();
    nshvc_screen screen = { .width = MOVIE_WIDTH, .height = PICTURE_HEIGHT };
    s32 width = MOVIE_WIDTH, height = PICTURE_HEIGHT, wide, high;
    const nshvc_material *material = NULL;
    nshvc_image image;
    nshvc_rect place;

    if (window.width > 0 && window.height > 0) {
        width = window.width;
        height = window.height;
        screen.aspect = NSHVC_ASPECT_FILL;
    }
    wide = width;
    high = width * PICTURE_HEIGHT / MOVIE_WIDTH;
    if (high > height) {
        wide = height * MOVIE_WIDTH / PICTURE_HEIGHT;
        high = height;
    }
    place.x0 = (float)((width - wide) / 2);
    place.y0 = (float)((height - high) / 2);
    place.x1 = place.x0 + (float)wide;
    place.y1 = place.y0 + (float)high;
    if (list.id == 0) {
        list = nshvc_draw_list_create();
        along_edges.shader = nshvc_shader_load("movie");
        along_edges_sharper = along_edges;
        along_edges_sharper.inputs[SHARPER] = sharper;
    }
    image = image_now();
    if (wide > BETWEEN_WIDTH) {
        image = between_of(image, &along_edges);
        material = &along_edges_sharper;
    } else if (wide > MOVIE_WIDTH) {
        material = &along_edges;
    }
    nshvc_screen_set(&screen);
    nshvc_draw_list_clear(list, (u32)width, (u32)height);
    nshvc_draw_image(list, image, &place, material);
    nshvc_picture_lists(&list, 1, (u32)movie_shown.faded * 255 / FADE_UPDATES << 24);      /* black over it */
}
