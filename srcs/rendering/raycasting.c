#include "cub3d.h"

double distance_between_2(double x1, double y1, double x2, double y2)
{
	double dx = x2 - x1;
	double dy = y2 - y1;
	return sqrt(dx*dx + dy*dy);
}

static int get_map_height(char **map)
{
	int i = 0;
	if (!map)
		return (0);
	while (map[i])
		i++;
	return (i);
}

static int	map_cell_state(t_control *main, int grid_x, int grid_y)
{
	size_t	row_len;

	if (grid_y < 0 || grid_y >= main->map_height || !main->map_grid[grid_y])
		return (-1);
	row_len = ft_strlen(main->map_grid[grid_y]);
	if (grid_x < 0 || (size_t)grid_x >= row_len)
		return (-1);
	if (main->map_grid[grid_y][grid_x] == '1')
		return (1);
	if (main->map_grid[grid_y][grid_x] == ' ')
		return (-1);
	return (0);
}



void	set_playerAngle()
{
	t_control *main;

	main = control_memo();
	if(main->player.direction == 'N')
		main->player.playerAngle = M_PI / 2;
	else if(main->player.direction == 'S')
		main->player.playerAngle = 3 * M_PI / 2;
	else if(main->player.direction == 'E')
		main->player.playerAngle = 0;
	else if(main->player.direction == 'W')
		main->player.playerAngle = M_PI;
}



void	initialize_data(int i)
{
	t_control *main;

	main = control_memo();
	main->ray.rayAngle = main->player.playerAngle - (FOV / 2) + (i * FOV / WIDTH);
	main->raydir.x = cos(main->ray.rayAngle);
    main->raydir.y = sin(main->ray.rayAngle);
}

void	set_facing_hit()
{
	t_control *main;

	main = control_memo();
	main->ray.is_facing_down = 0;
	main->ray.is_facing_up = 0;
	main->ray.is_facing_right = 0;
	main->ray.is_facing_left = 0;
	main->ray.xStep_v = 0;
	main->ray.yStep_h = 0;
	main->v_distance = INFINITY;
	main->h_distance = INFINITY;

	if(main->raydir.y > 0.0)
	{
		main->ray.yStep_h = 1;
		main->ray.is_facing_down = 1;
	}
	else if(main->raydir.y < 0.0)
	{
		main->ray.is_facing_up = 1;
		main->ray.yStep_h = -1;
	}
	if(main->raydir.x > 0.0)
	{
		main->ray.is_facing_right = 1;
		main->ray.xStep_v = 1;
	}
	else if (main->raydir.x < 0.0)
	{
		main->ray.is_facing_left = 1;
		main->ray.xStep_v = -1;
	}
}

void	find_horizontal_intersection()
{
	t_control	*main;
	int			x;
	int			y;
	int			cell_state;

	main = control_memo();
	if (fabs(main->raydir.y) < 1e-9)
	{
		main->h_distance = INFINITY;
		return ;
	}
	if(main->ray.is_facing_down)
		main->ray.next_h_y = floor(main->player.y) + 1.0;
	else
		main->ray.next_h_y = floor(main->player.y);
	
	main->ray.next_h_x = main->player.x + (main->ray.next_h_y - main->player.y) / tan(main->ray.rayAngle);
	main->ray.xStep_h = main->ray.yStep_h / tan(main->ray.rayAngle);
	
	x = (int)floor(main->ray.next_h_x);
	y = (int)floor(main->ray.next_h_y);
	if (main->ray.is_facing_up && y > 0) // -1 in y about check y up :> if dont - in y you check here in y to plyer 
		y--;
	
	cell_state = map_cell_state(main, x, y);
	while (cell_state == 0)
	{
		main->ray.next_h_x += main->ray.xStep_h;
		main->ray.next_h_y += main->ray.yStep_h;
		x = (int)floor(main->ray.next_h_x);
		y = (int)floor(main->ray.next_h_y);
		if (main->ray.is_facing_up && y > 0)
			y--;
		cell_state = map_cell_state(main, x, y);
	}
	main->h_distance = distance_between_2(main->player.x, main->player.y, main->ray.next_h_x, main->ray.next_h_y);
}

	void	find_vertical_intersection()
	{
		t_control	*main;
		int			x;
		int			y;
		int			cell_state;
		double		xStep;
		double		yStep;

		main = control_memo();
		if (fabs(main->raydir.x) < 1e-9)
		{
			main->v_distance = INFINITY;
			return ;
		}
		if(main->ray.is_facing_right)
			main->ray.next_v_x = floor(main->player.x) + 1.0;
		else
			main->ray.next_v_x = floor(main->player.x);
		
		main->ray.next_v_y = main->player.y + (main->ray.next_v_x - main->player.x) * tan(main->ray.rayAngle);
		main->ray.yStep_v = main->ray.xStep_v * tan(main->ray.rayAngle);
		
		x = (int)floor(main->ray.next_v_x);
		y = (int)floor(main->ray.next_v_y);
		if (main->ray.is_facing_left && x > 0) // // -1 in x about check y up :> if dont - in x you check here in x to plyer 
			x--;
		
		cell_state = map_cell_state(main, x, y);
		while (cell_state == 0)
		{
			main->ray.next_v_x += main->ray.xStep_v;
			main->ray.next_v_y += main->ray.yStep_v;
			x = (int)floor(main->ray.next_v_x);
			y = (int)floor(main->ray.next_v_y);
			if (main->ray.is_facing_left && x > 0)
				x--;
			cell_state = map_cell_state(main, x, y);
		}
		main->v_distance = distance_between_2(main->player.x, main->player.y, main->ray.next_v_x, main->ray.next_v_y);
	}

void	calculate_ray_to_wall(t_control *main)
{
	int	i;
	int	side;
	t_texture *tex;
	static int debug_once = 0;

	if (!main || !main->map_grid)
		return;
	main->map_height = get_map_height(main->map_grid);
	main->player.playerAngle = atan2(main->dir.y, main->dir.x);	
	i = 0;
	while (i < WIDTH)
	{
		main->perpWallDist = INFINITY;
		initialize_data(i);
		set_facing_hit();
		find_horizontal_intersection();
		find_vertical_intersection();
		
		// if (main->h_distance == INFINITY && main->v_distance == INFINITY)
		// {
		// 	paint_line(main, i, 0, HEIGHT / 2, main->ceiling_color);
		// 	paint_line(main, i, HEIGHT / 2, HEIGHT, main->floor_color);
		// 	i++;
		// 	continue;
		// }
		
		if (main->h_distance < main->v_distance)
		{
			main->perpWallDist = main->h_distance;
			side = 1;

			main->wallX = main->ray.next_h_x / 1.0;
			main->wallX = main->wallX - floor(main->wallX);
		}
		else
		{
			main->perpWallDist = main->v_distance;
			side = 0;
			main->wallX = main->ray.next_v_y / 1.0;
			main->wallX = main->wallX - floor(main->wallX);
		}
		// if (main->wallX < 0)
		// 	main->wallX += 1.0;
		
		main->perpWallDist *= cos(main->ray.rayAngle - main->player.playerAngle);
		// if (!isfinite(main->perpWallDist) || main->perpWallDist < 0.001)
		// 	main->perpWallDist = 0.001;
		
		main->lineHeight = HEIGHT / main->perpWallDist;
		
		main->drawstart = (HEIGHT / 2) - (main->lineHeight / 2);
		main->drawend = (HEIGHT / 2) + (main->lineHeight / 2);
		if (main->drawstart < 0)
			main->drawstart = 0;
		if (main->drawend >= HEIGHT)
			main->drawend = HEIGHT - 1;
		
		main->texx = (int)(main->wallX * textureWidth);
		// if ((side == 0 && main->raydir.x > 0) || (side == 1 && main->raydir.y < 0))
		// 	main->texx = textureWidth - main->texx - 1;
		// if (main->texx < 0)
		// 	main->texx = 0;
		// if (main->texx >= textureWidth)
		// 	main->texx = textureWidth - 1;
		main->steP = (double) ((double) textureHeight / (double) main->lineHeight);
		main->texPos = (main->drawstart - W_HIGHT / 2 + main->lineHeight / 2) * main->steP;
		
		 		//part diali li zedt!!!!
		paint_line(main, i, 0, main->drawstart, main->ceiling_color);
		paint_line(main, i, main->drawend, HEIGHT, main->floor_color);
		if (side == 0) 
		{
    		if (main->raydir.x > 0)
        		paint_texture_line(main, i, main->drawstart, main->drawend, &main->east_tex);
    		else
        		paint_texture_line(main, i, main->drawstart, main->drawend, &main->west_tex);
		}
		else
		{
    		if (main->raydir.y > 0)
        		paint_texture_line(main, i, main->drawstart, main->drawend, &main->south_tex);
    		else
        		paint_texture_line(main, i, main->drawstart, main->drawend, &main->north_tex);
		}
		i++;
	}
}









// #include "cub3d.h"
// static void	make_ray_position(t_control *main)
// {
// 	main->Map.x = ((int)main->player.x);
// 	main->Map.y = ((int)main->player.y);
// }

// static void	calculate_delta_distance(t_control *main) // if raydir.y/x == 0 !!!!!
// {
// 	if(main->raydir.x == 0)
// 		main->delta_dist.x = INFINITY;
// 	else
// 		main->delta_dist.x = fabs(1 / main->raydir.x);
// 	if(main->raydir.y == 0)
// 		main->delta_dist.y = INFINITY;
// 	else
// 		main->delta_dist.y = fabs(1 / main->raydir.y);
// }

// static void	make_step(t_control *main)
// {
// 	if(main->raydir.x > 0)
// 		main->step.x = 1;
// 	else
// 		main->step.x = -1;
// 	if(main->raydir.y > 0)
// 		main->step.y = 1;
// 	else
// 		main->step.y = -1;
// }

// static void	make_side_distance(t_control *main)
// {
//     if(main->step.x < 0)
//         main->side_dist.x = (main->player.x - main->Map.x) * main->delta_dist.x;
//     else
//         main->side_dist.x = (main->Map.x + 1.0 - main->player.x) * main->delta_dist.x;
//     if(main->step.y < 0)
//         main->side_dist.y = (main->player.y - main->Map.y) * main->delta_dist.y;
//     else
//         main->side_dist.y = (main->Map.y + 1.0 - main->player.y) * main->delta_dist.y;
// }


// void	calculate_ray_to_wall(t_control *main) // this is last method 
// {
// 	int i;
// 	int	x;
// 	int	y;
// 	int side = -1;

// 	i = 0;
// 	while(i < WIDTH)
// 	{
// 		main->camerax = 2.0 * i / (double)WIDTH - 1.0;
// 		calculate_ray_direction(main);
// 				//  DDA to find wall
// 		make_ray_position(main);
// 		calculate_delta_distance(main);
// 		make_step(main);
// 		make_side_distance(main);
//         x = (int)main->Map.x;
// 		y = (int)main->Map.y;
// 		while(main->map_grid[y][x] != '1')
// 		{

// 			// if (x < 0 || x >= 53 || y < 0 || y >= 33) 
// 			// 	break;
// 			if(main->side_dist.x < main->side_dist.y)
// 			{
// 				x += main->step.x;
// 				main->side_dist.x += main->delta_dist.x;
// 				side = 0;
// 			}
// 			else
// 			{
// 				y += main->step.y;
// 				main->side_dist.y += main->delta_dist.y;
// 				side = 1;
// 			}
// 		}
// 		if(side == 0)
// 			main->perpWallDist = (main->side_dist.x - main->delta_dist.x);
// 		else
// 			main->perpWallDist = (main->side_dist.y - main->delta_dist.y);
// 			// Add safety check:
// 		if (main->perpWallDist <= 0.0)
//     		main->perpWallDist = 0.1;  // Small safe value`
// 		main->lineHeight = W_HIGHT / main->perpWallDist;
// 		main->drawstart = (W_HIGHT/ 2) -  (main->lineHeight / 2);
// 		if(main->drawstart < 0)
// 			main->drawstart = 0;
// 		main->drawend = (W_HIGHT/ 2) +  (main->lineHeight / 2);
// 		if(main->drawend >= W_HIGHT)
// 			main->drawend = W_HIGHT - 1;
// 		if(side == 0)
// 			main->wallX = main->player.y + main->perpWallDist * main->raydir.y;
// 		else
// 			main->wallX = main->player.x + main->perpWallDist * main->raydir.x;
// 		main->wallX -= floor(main->wallX);
// 		main->texx = (int) (main->wallX * (double) textureWidth);

// 		// if ((side == 0 && main->raydir.x > 0) || (side == 1 && main->raydir.y < 0))
//     	// 	main->texx = textureWidth - main->texx - 1;
// 		main->steP = (double) ((double) textureHeight / (double) main->lineHeight);
// 		main->texPos = (main->drawstart - W_HIGHT / 2 + main->lineHeight / 2) * main->steP;


// 		//part diali li zedt!!!!
// 		paint_line(main, i, 0, main->drawstart, main->ceiling_color);
// 		paint_line(main, i, main->drawend, HEIGHT, main->floor_color);
// 		if (side == 0) 
// 		{
//     		if (main->raydir.x > 0)
//         		paint_texture_line(main, i, main->drawstart, main->drawend, &main->east_tex);
//     		else
//         		paint_texture_line(main, i, main->drawstart, main->drawend, &main->west_tex);
// 		}
// 		else
// 		{
//     		if (main->raydir.y > 0)
//         		paint_texture_line(main, i, main->drawstart, main->drawend, &main->south_tex);
//     		else
//         		paint_texture_line(main, i, main->drawstart, main->drawend, &main->north_tex);
// 		}
// 		i++;
// 	}
// }